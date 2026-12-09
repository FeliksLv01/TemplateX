#include <algorithm>

#include "core/base/parse_utils.h"
#include "core/renderer/template_assembler_internal.h"

namespace templatex::assembler_internal {
Value Evaluate(const IRValue& v, const Value& context, const ExpressionTable& cache, size_t depth,
               std::vector<std::string>* reads) {
  if (depth > 32) {
    Fail("binding depth exceeded");
  }
  if (auto literal = v.literal()) {
    return *literal;
  }
  if (auto ref = v.expression()) {
    const auto& expression = cache.expressions.at(ref->index);
    ++cache.evaluations;
    ExpressionResult result;
    auto status = reads ? expression->EvaluateValidated(context, &result, *reads)
                        : expression->EvaluateValidated(context, &result);
    if (!status.ok()) {
      Fail(status.message());
    }
    return std::move(result.value);
  }
  if (auto array = std::get_if<IRValue::Array>(&v.data)) {
    Value::Array result;
    for (const auto& item : *array) {
      result.push_back(Evaluate(item, context, cache, depth + 1, reads));
    }
    return Value(std::move(result));
  }
  Value::Object result;
  for (const auto& [key, item] : std::get<IRValue::Object>(v.data)) {
    result.emplace(key, Evaluate(item, context, cache, depth + 1, reads));
  }
  return Value(std::move(result));
}

Value EvaluateProperty(const IRValue& value, const PropertyDefinition* property,
                       const Value& context, const ExpressionTable& cache,
                       std::vector<std::string>* reads) {
  if (property && property->domain == PropertyDomain::kStyle) {
    const auto type = property->type;
    const bool color =
        type == PropertyValueType::kColor || type == PropertyValueType::kBorderColors;
    const bool font = type == PropertyValueType::kFontSize ||
                      type == PropertyValueType::kFontWeight ||
                      type == PropertyValueType::kLineHeight;
    if ((color || font) && value.expression()) {
      const auto& reference = cache.theme_references.at(value.expression()->index);
      if (!reference.keys.empty() && reference.keys[1] == (color ? "color" : "font")) {
        ++cache.evaluations;
        const Value* current = &context;
        for (const auto& key : reference.keys) {
          const auto* object = current->As<Value::Object>();
          if (!object) {
            Fail("MissingError: " + reference.path);
          }
          auto entry = object->find(key);
          if (entry == object->end()) {
            Fail("MissingError: " + reference.path);
          }
          current = &entry->second;
        }
        if (reads) {
          reads->push_back(reference.path);
        }
        return *current;
      }
    }
  }
  return Evaluate(value, context, cache, 0, reads);
}

}  // namespace templatex::assembler_internal

namespace templatex {

using namespace assembler_internal;

Value TemplateAssembler::Impl::Context(const Value& state, const Value* item, size_t index,
                                       const Value* event, const Value* component_props,
                                       bool include_data) {
  Value::Object context;
  context.emplace("theme", theme);
  if (component_props) {
    context.emplace("props", *component_props);
  }
  if (!component_props || include_data) {
    context.emplace("data", state);
  }
  if (item) {
    context.emplace("item", *item);
    context.emplace("index", Value(static_cast<double>(index)));
  }
  if (event) {
    context.emplace("event", *event);
  }
  return Value(std::move(context));
}

Value TemplateAssembler::Impl::Resolve(Binding binding, const Value& context,
                                       const ExpressionTable& expressions, Snapshot& out,
                                       const Value* component_props,
                                       const std::set<size_t>* affected,
                                       const PropertyDefinition* override_property) {
  binding.component_props = component_props ? *component_props : Value();
  if (binding.property && binding.property->id == PropertyId::kItems && !component_props) {
    if (auto ref = binding.source->expression()) {
      const auto& path = expressions.expressions.at(ref->index)->StaticMemberPath();
      if (path.size() == 2 && path.front() == kDataRoot) {
        const auto& data = *context.As<Value::Object>()->at("data").As<Value::Object>();
        auto it = data.find(path[1]);
        if (it == data.end()) {
          Fail("MissingError: missing list items");
        }
        ++expressions.evaluations;
        binding.reads.push_back("/data/" + EscapePointerSegment(path[1]));
        out.AddBinding(std::move(binding));
        return it->second;
      }
    }
  }
  auto old = current.binding_lookup.find({binding.id, binding.source});
  if (affected && old != current.binding_lookup.end() && !affected->contains(old->second)) {
    const auto& previous = current.bindings[old->second];
    if (previous.item == binding.item &&
        (previous.index == binding.index ||
         !std::binary_search(previous.reads.begin(), previous.reads.end(), "/index")) &&
        previous.component_props == binding.component_props) {
      binding.evaluated = previous.evaluated;
      auto value = binding.evaluated;
      binding.reads = previous.reads;
      out.AddBinding(std::move(binding));
      return value;
    }
  }
  auto& reads = binding.reads;
  auto value =
      EvaluateProperty(*binding.source, override_property ? override_property : binding.property,
                       context, expressions, &reads);
  if (!reads.empty()) {
    binding.evaluated = value;
    NormalizeReads(reads);
    out.AddBinding(std::move(binding));
  }
  return value;
}

void TemplateAssembler::Impl::PatchValues(const Value& values) {
  Value next;
  auto status = state.PreparePatch(values, &next);
  if (!status.ok()) {
    Fail(status.message());
  }
  std::set<std::string, std::less<>> changed;
  for (const auto& [name, value] : *values.As<Value::Object>()) {
    auto old = state.ReadTopLevel(name);
    if (!old || *old != value) {
      changed.insert("/data/" + EscapePointerSegment(name));
    }
  }
  RefreshBindings(std::move(next), changed);
}

void TemplateAssembler::Impl::RefreshBindings(Value next,
                                              const std::set<std::string, std::less<>>& changed) {
  auto status = Status::Ok();
  if (changed.empty()) {
    status = state.Replace(std::move(next));
    if (!status.ok()) {
      Fail(status.message());
    }
    return;
  }
  bool structural = false;
  std::set<size_t> affected;
  for (const auto& path : changed) {
    auto consumers = current.dependencies.ConsumersFor(path);
    affected.insert(consumers.begin(), consumers.end());
  }
  for (auto index : affected) {
    const auto& binding = current.bindings[index];
    if ((!binding.property && binding.custom_name.empty()) ||
        (binding.property && binding.property->scope == UpdateScope::kStructure)) {
      structural = true;
      break;
    }
  }
  if (structural) {
    auto snapshot = BuildTree(*definition, next, true, &affected);
    Publish(std::move(snapshot), true);
    status = state.Replace(std::move(next));
    if (!status.ok()) {
      Fail(status.message());
    }
    return;
  }

  struct Change {
    size_t index;
    Value value;
    std::vector<std::string> reads;
  };

  std::vector<Change> updates;
  for (auto i : affected) {
    auto& binding = current.bindings[i];
    std::vector<std::string> reads;
    auto value = EvaluateProperty(
        *binding.source, binding.property,
        Context(next, binding.has_item ? &binding.item : nullptr, binding.index, nullptr,
                binding.component_props.is_null() ? nullptr : &binding.component_props),
        definition->bindings, &reads);
    std::string error;
    if (!binding.property) {
      if (!MatchesType(value, binding.custom_type)) {
        Fail(binding.id + ".props." + binding.custom_name + " must be " + binding.custom_type);
      }
    } else if (!ValidateProperty(*binding.property, value, &error)) {
      Fail(binding.id + "." +
           (binding.property->domain == PropertyDomain::kProps ? "props." : "style.") +
           std::string(binding.property->name) + " " + error);
    }
    NormalizeReads(reads);
    updates.push_back({i, std::move(value), std::move(reads)});
  }
  auto dependencies = current.dependencies;
  for (auto& update : updates) {
    dependencies.Replace(update.index, update.reads);
  }
  std::map<std::string, ElementData, std::less<>> node_updates;
  for (auto& update : updates) {
    auto& binding = current.bindings[update.index];
    auto* node = elements.Find(binding.id);
    if (!node) {
      Fail("binding node missing");
    }
    auto candidate =
        node_updates.try_emplace(binding.id, static_cast<const ElementData&>(*node)).first;
    auto* entry = &candidate->second;
    if (!binding.property) {
      entry->custom_props.Write()[binding.custom_name] = std::move(update.value);
      continue;
    }
    auto status =
        entry->ApplyProperty(binding.property->domain, binding.property->name, update.value);
    if (!status.ok()) {
      Fail(binding.id + " property update " + status.message());
    }
  }
  for (auto& [id, data] : node_updates) {
    auto update_status = elements.UpdateResolvedData(id, std::move(data));
    if (!update_status.ok()) {
      Fail(update_status.message());
    }
  }
  status = state.Replace(std::move(next));
  if (!status.ok()) {
    Fail(status.message());
  }
  for (auto& update : updates) {
    auto& binding = current.bindings[update.index];
    // Custom values may have been moved into node_updates above.
    binding.evaluated = binding.property
                            ? std::move(update.value)
                            : elements.Find(binding.id)->custom_props.at(binding.custom_name);
    binding.reads = std::move(update.reads);
  }
  current.dependencies = std::move(dependencies);
}

std::string TemplateAssembler::UpdateTheme(std::string_view input) {
  try {
    auto next = ParseInput(input);
    Keys(next, {"color", "font"});
    constexpr const char* kColorGroup = "color";
    for (const char* group : {kColorGroup, "font"}) {
      auto entry = Field(next, group);
      auto entries = entry ? entry->As<Value::Object>() : nullptr;
      if (!entries || entries->size() > 256) {
        Fail(std::string("theme.") + group + " must be object (max 256 tokens)");
      }
      for (const auto& [name, token] : *entries) {
        if (name.empty() || name.size() > 64) {
          Fail("invalid theme token name");
        }
        if (std::string_view(group) == kColorGroup) {
          auto property = FindProperty(ComponentType::kText, PropertyDomain::kStyle, "color");
          std::string error;
          if (!ValidateProperty(*property, token, &error)) {
            Fail("theme.color " + error);
          }
        } else {
          Keys(token, {"fontSize", "fontWeight", "lineHeight"});
          if (!Field(token, "fontSize") || !Field(token, "fontWeight")) {
            Fail("theme.font requires fontSize and fontWeight");
          }
          for (const auto& [field, value] : *token.As<Value::Object>()) {
            auto property = FindProperty(ComponentType::kText, PropertyDomain::kStyle, field);
            std::string error;
            if (!property || !ValidateProperty(*property, value, &error)) {
              Fail("theme.font " + error);
            }
          }
        }
      }
    }
    if (next == impl_->theme) {
      return "{}";
    }
    std::set<std::string, std::less<>> changed;
    const auto& old_groups = *impl_->theme.As<Value::Object>();
    for (const auto& [group, value] : *next.As<Value::Object>()) {
      const auto& old = *old_groups.at(group).As<Value::Object>();
      const auto& entries = *value.As<Value::Object>();
      for (const auto& [key, token] : entries) {
        auto prior = old.find(key);
        if (prior == old.end() || prior->second != token) {
          changed.insert("/theme/" + group + "/" + EscapePointerSegment(key));
        }
      }
      for (const auto& [key, token] : old) {
        if (!entries.contains(key)) {
          changed.insert("/theme/" + group + "/" + EscapePointerSegment(key));
        }
      }
    }
    auto previous = impl_->theme;
    impl_->theme = std::move(next);
    try {
      if (impl_->loaded) {
        impl_->RefreshBindings(impl_->state.root(), changed);
      }
    } catch (...) {
      impl_->theme = std::move(previous);
      throw;
    }
    return "{}";
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal theme update failure");
  }
}

std::string TemplateAssembler::UpdateData(std::string_view input) {
  try {
    auto patch = ParseInput(input, true);
    if (!impl_->loaded || !patch.Is<Value::Object>()) {
      Fail("data patch must be object on loaded instance");
    }
    impl_->PatchValues(patch);
    return "{}";
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal update failure");
  }
}

}  // namespace templatex
