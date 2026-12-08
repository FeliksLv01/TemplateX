#include "core/renderer/template_assembler.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <vector>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "core/base/logging.h"
#include "core/binary/decoded_template.h"
#include "core/binding/dependency_index.h"
#include "core/component/property_catalog.h"
#include "core/expression/expression_engine.h"
#include "core/renderer/dom/element_manager.h"
#include "core/state/state_store.h"
#include "core/value/json_value.h"

namespace templatex {
namespace {
namespace json = templatex_rapidjson;
using J = json::Value;
using Allocator = json::Document::AllocatorType;

struct ThemeReference {
  std::vector<std::string> keys;
  std::string path;
};

struct Cache {
  std::map<std::string, ThemeReference> theme_references;
  std::map<std::string, std::shared_ptr<const CompiledExpression>> expressions;
  mutable size_t evaluations = 0;
};

struct Failure {
  std::string message;
};

[[noreturn]] void Fail(std::string message) { throw Failure{std::move(message)}; }

std::string String(const J& v) { return {v.GetString(), v.GetStringLength()}; }

std::string Pointer(std::string key) {
  std::string out;
  out.reserve(key.size());
  for (char c : key) {
    if (c == '~') {
      out += "~0";
    } else if (c == '/') {
      out += "~1";
    } else {
      out += c;
    }
  }
  return out;
}

const J* Field(const J& v, const char* key) {
  if (!v.IsObject()) {
    return nullptr;
  }
  auto i = v.FindMember(key);
  return i == v.MemberEnd() ? nullptr : &i->value;
}

std::string Text(const J& v, const char* key) {
  auto p = Field(v, key);
  return p && p->IsString() ? String(*p) : std::string();
}

std::string Encode(const J& v) {
  json::StringBuffer b;
  json::Writer<json::StringBuffer> w(b);
  v.Accept(w);
  return {b.GetString(), b.GetSize()};
}

std::string Error(const std::string& message) {
  Log(LogLevel::kError, message);
  json::Document d;
  d.SetObject();
  d.AddMember("error", J(message.c_str(), d.GetAllocator()), d.GetAllocator());
  return Encode(d);
}

void Validate(const J& v, size_t& count, size_t depth = 0, size_t limit = 10000) {
  if (++count > limit || depth > 32) {
    Fail("JSON budget exceeded");
  }
  if (v.IsNumber() &&
      (!std::isfinite(v.GetDouble()) || (std::trunc(v.GetDouble()) == v.GetDouble() &&
                                         std::abs(v.GetDouble()) > 9007199254740991.0))) {
    Fail("invalid or unsafe number");
  }
  if (v.IsArray()) {
    for (auto& x : v.GetArray()) {
      Validate(x, count, depth + 1, limit);
    }
  }
  if (v.IsObject()) {
    std::set<std::string> keys;
    for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) {
      if (!keys.insert(String(i->name)).second) {
        Fail("duplicate JSON key");
      }
      Validate(i->value, count, depth + 1, limit);
    }
  }
}

json::Document Parse(std::string_view input, bool business_data = false) {
  if (input.size() > kMaxJsonBytes) {
    Fail("JSON exceeds 1 MiB");
  }
  json::Document d;
  d.Parse<json::kParseValidateEncodingFlag | json::kParseIterativeFlag |
          json::kParseFullPrecisionFlag>(input.data(), input.size());
  if (d.HasParseError()) {
    Fail("invalid JSON");
  }
  size_t count = 0;
  Validate(d, count, 0, business_data ? kMaxDataNodes + 10000 : 10000);
  return d;
}

J ToJson(const Value& v, Allocator& a) {
  if (v.is_null()) {
    return J();
  }
  if (auto p = std::get_if<bool>(&v.storage())) {
    return J(*p);
  }
  if (auto p = std::get_if<double>(&v.storage())) {
    return J(*p);
  }
  if (auto p = std::get_if<std::string>(&v.storage())) {
    return J(p->data(), static_cast<json::SizeType>(p->size()), a);
  }
  if (auto p = std::get_if<Value::Array>(&v.storage())) {
    J out(json::kArrayType);
    for (auto& x : *p) {
      out.PushBack(ToJson(x, a), a);
    }
    return out;
  }
  J out(json::kObjectType);
  for (auto& [k, x] : std::get<Value::Object>(v.storage())) {
    out.AddMember(J(k.data(), static_cast<json::SizeType>(k.size()), a), ToJson(x, a), a);
  }
  return out;
}

std::string Source(const J& v) {
  if (!v.IsString()) {
    return {};
  }
  auto s = String(v);
  if (!s.starts_with("${")) {
    return {};
  }
  if (!s.ends_with("}") || s.size() <= 3) {
    Fail("expression must occupy the entire value");
  }
  return s.substr(2, s.size() - 3);
}

ThemeReference ThemeReferenceFromPath(const std::vector<std::string>& keys) {
  const bool color = keys.size() == 3 && keys[0] == "theme" && keys[1] == "color";
  const bool font = keys.size() == 4 && keys[0] == "theme" && keys[1] == "font" &&
                    (keys[3] == "fontSize" || keys[3] == "fontWeight" || keys[3] == "lineHeight");
  if (!color && !font) {
    return {};
  }
  ThemeReference reference{keys, {}};
  for (const auto& key : keys) {
    reference.path += "/" + Pointer(key);
  }
  return reference;
}

void CompileValues(const J& v, Cache& cache) {
  auto source = Source(v);
  if (!source.empty() && !cache.expressions.contains(source)) {
    if (cache.expressions.size() >= 256) {
      Fail("expression cache budget exceeded");
    }
    std::shared_ptr<const CompiledExpression> compiled;
    auto status = CompiledExpression::Compile(source, &compiled);
    if (!status.ok()) {
      Fail(status.message());
    }
    auto reference = ThemeReferenceFromPath(compiled->StaticMemberPath());
    cache.expressions.emplace(source, std::move(compiled));
    if (!reference.keys.empty()) {
      cache.theme_references.emplace(source, std::move(reference));
    }
  }
  if (v.IsArray()) {
    for (auto& x : v.GetArray()) {
      CompileValues(x, cache);
    }
  }
  if (v.IsObject()) {
    for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) {
      CompileValues(i->value, cache);
    }
  }
}

Value Evaluate(const J& v, const Value& context, const Cache& cache, size_t depth = 0,
               std::vector<std::string>* reads = nullptr) {
  if (depth > 32) {
    Fail("binding depth exceeded");
  }
  auto source = Source(v);
  if (!source.empty()) {
    auto i = cache.expressions.find(source);
    if (i == cache.expressions.end()) {
      Fail("expression not compiled");
    }
    ++cache.evaluations;
    ExpressionResult result;
    auto status = reads ? i->second->EvaluateValidated(context, &result, *reads)
                        : i->second->EvaluateValidated(context, &result);
    if (!status.ok()) {
      Fail(status.message());
    }
    return std::move(result.value);  // Evaluated strings/objects are data, never executed again.
  }
  if (v.IsString()) {
    auto s = String(v);
    if (s.starts_with("$${") && s.ends_with("}")) {
      s.erase(0, 1);
    }
    return Value(std::move(s));
  }
  if (v.IsArray()) {
    Value::Array a;
    for (auto& x : v.GetArray()) {
      a.push_back(Evaluate(x, context, cache, depth + 1, reads));
    }
    return Value(std::move(a));
  }
  if (v.IsObject()) {
    Value::Object o;
    for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) {
      o.emplace(String(i->name), Evaluate(i->value, context, cache, depth + 1, reads));
    }
    return Value(std::move(o));
  }
  return ValueFromJson(v);
}

Value EvaluateProperty(const J& value, const PropertyDefinition* property, const Value& context,
                       const Cache& cache, std::vector<std::string>* reads) {
  if (property && property->domain == PropertyDomain::kStyle) {
    const auto type = property->type;
    const bool color =
        type == PropertyValueType::kColor || type == PropertyValueType::kBorderColors;
    const bool font = type == PropertyValueType::kFontSize ||
                      type == PropertyValueType::kFontWeight ||
                      type == PropertyValueType::kLineHeight;
    if (color || font) {
      auto found = cache.theme_references.find(Source(value));
      if (found != cache.theme_references.end() &&
          found->second.keys[1] == (color ? "color" : "font")) {
        ++cache.evaluations;
        const auto& reference = found->second;
        const Value* current = &context;
        for (const auto& key : reference.keys) {
          const auto* object = std::get_if<Value::Object>(&current->storage());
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

void Keys(const J& v, std::initializer_list<std::string_view> allowed) {
  if (!v.IsObject()) {
    Fail("expected object");
  }
  for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) {
    auto name = String(i->name);
    bool found = false;
    for (auto key : allowed) {
      found |= name == key;
    }
    if (!found) {
      Fail("unsupported field: " + name);
    }
  }
}

bool MatchesType(const Value& value, const std::string& expected) {
  return (expected == "string" && std::holds_alternative<std::string>(value.storage())) ||
         (expected == "number" && std::holds_alternative<double>(value.storage())) ||
         (expected == "boolean" && std::holds_alternative<bool>(value.storage())) ||
         (expected == "object" && std::holds_alternative<Value::Object>(value.storage())) ||
         (expected == "array" && std::holds_alternative<Value::Array>(value.storage()));
}

bool ValidTypeName(const std::string& name) {
  return !name.empty() && name.size() <= 64 &&
         (std::isalpha(static_cast<unsigned char>(name.front())) || name.front() == '_') &&
         std::all_of(name.begin(), name.end(),
                     [](unsigned char c) { return std::isalnum(c) || c == '_'; });
}

struct CustomDefinition {
  std::map<std::string, std::string> props;
  bool can_have_children = false;
  bool catalog_component = false;
};

struct Listener {
  const J* params = nullptr;
  const J* actions = nullptr;
  bool stop = false;
};

Listener ReadListener(const J& source, bool gesture, bool target) {
  if (gesture && target) {
    Keys(source, {"action", "params", "actions", "capture", "stopPropagation"});
  } else if (gesture) {
    Keys(source, {"action", "params", "actions", "stopPropagation"});
  } else {
    Keys(source, {"action", "params", "actions"});
  }
  Listener listener{Field(source, "params"), Field(source, "actions")};
  if (listener.actions) {
    if (!listener.actions->IsArray() || listener.params || Field(source, "action")) {
      Fail("actions requires a separate array of steps");
    }
    for (const auto& step : listener.actions->GetArray()) {
      Keys(step, {"type", "when", "params"});
      if (Text(step, "type").empty()) {
        Fail("action step requires nonempty type");
      }
      if (auto when = Field(step, "when"); when && !when->IsBool() && Source(*when).empty()) {
        Fail("when requires a boolean expression");
      }
      if (auto params = Field(step, "params");
          params && !params->IsObject() && Source(*params).empty()) {
        Fail("params requires an object expression");
      }
    }
  } else if (listener.params || Field(source, "action")) {
    if (!listener.params || Text(source, "action") != "set") {
      Fail("event requires set action and params");
    }
  } else if (!Field(source, "capture")) {
    Fail("event requires a listener");
  }
  if (auto stop = Field(source, "stopPropagation")) {
    if (!stop->IsBool()) {
      Fail("stopPropagation must be boolean");
    }
    listener.stop = stop->GetBool();
  }
  return listener;
}

struct EventBinding {
  std::string name;
  std::string target_id;
  Listener listener;
  Listener capture;
  Value item;
  size_t index;
  bool has_item;
  Value component_props;
};

struct Binding {
  std::string id;
  const PropertyDefinition* property;
  const J* source;
  Value item;
  size_t index;
  bool has_item;
  std::string custom_name = {};
  std::string custom_type = {};
  Value evaluated = {};
  Value component_props = {};
  std::vector<std::string> reads = {};
};

void NormalizeReads(std::vector<std::string>& reads) {
  std::sort(reads.begin(), reads.end());
  reads.erase(std::unique(reads.begin(), reads.end()), reads.end());
  // Concrete reads shadow broad ancestor subscriptions. Item data is scoped to its binding.
  for (std::string_view ancestor : {"/data", "/theme", "/theme/color", "/theme/font"}) {
    auto it = std::lower_bound(reads.begin(), reads.end(), ancestor);
    if (it == reads.end() || *it != ancestor) {
      continue;
    }
    if (std::any_of(it + 1, reads.end(), [&](std::string_view path) {
          return path.size() > ancestor.size() && path.starts_with(ancestor) &&
                 path[ancestor.size()] == '/';
        })) {
      reads.erase(it);
    }
  }
  std::erase(reads, "/item");
}

std::string FitFromMode(const std::string& mode) {
  if (mode == "aspectFit") {
    return "contain";
  }
  if (mode == "aspectFill") {
    return "cover";
  }
  if (mode == "center") {
    return "none";
  }
  return "fill";
}

struct ListModel {
  const J* cells = nullptr;
  const J* composites = nullptr;
  // Direct state fields stay in StateStore. Computed arrays own an immutable snapshot.
  std::optional<std::string> field;
  Value rows;
  Value component_props;
  std::vector<std::string> stack;
  size_t depth = 0;
};

struct RowEdit {
  const std::string& field;
  const std::string& key;
  size_t position;
  bool insert;
};

struct Snapshot {
  // Present only while building a structural candidate for a single validated edit.
  const RowEdit* edit = nullptr;
  std::map<std::string, std::shared_ptr<const ListModel>> lists;
  std::shared_ptr<Element> root;
  std::map<std::string, EventBinding> events;
  std::map<std::string, std::string> handles;
  std::set<std::string> ids;
  std::vector<Binding> bindings;
  DependencyIndex dependencies;
  std::map<std::pair<std::string, const J*>, size_t> binding_lookup;

  void Keep(const std::function<bool(const std::string&)>& keep) {
    std::erase_if(events, [&](const auto& entry) { return !keep(entry.second.target_id); });
    std::erase_if(handles, [&](const auto& entry) { return !keep(entry.first); });
    std::erase_if(lists, [&](const auto& entry) { return !keep(entry.first); });
    auto previous = std::move(bindings);
    bindings.clear();
    binding_lookup.clear();
    dependencies = DependencyIndex();
    for (auto& binding : previous) {
      if (!keep(binding.id)) {
        continue;
      }
      AddBinding(std::move(binding));
    }
  }

  void AddBinding(Binding binding) {
    binding_lookup.emplace(std::make_pair(binding.id, binding.source), bindings.size());
    dependencies.Replace(bindings.size(), binding.reads);
    bindings.push_back(std::move(binding));
  }
};

std::atomic<uint64_t> next_instance{0};
}  // namespace

struct TemplateAssembler::Impl {
  std::string Install(TemplateAssembler& owner, json::Document& next, Cache cache,
                      const Value& state, size_t initial_root_list_count,
                      std::shared_ptr<const std::string> owner_bytes) {
    StateStore candidate_state(kMaxDataNodes);
    auto state_status = candidate_state.Replace(state);
    if (!state_status.ok()) {
      Fail(state_status.message());
    }
    auto old_windows = std::move(list_windows);
    list_windows.clear();
    Snapshot snapshot;
    try {
      snapshot = BuildTree(next, state, cache, false);
      for (const auto& [id, model] : snapshot.lists) {
        if (model->field) {
          state_status = candidate_state.IndexRows(*model->field);
          if (!state_status.ok()) {
            Fail(state_status.message());
          }
        }
      }
      Publish(std::move(snapshot), true);
    } catch (...) {
      list_windows = std::move(old_windows);
      throw;
    }
    this->state.CommitReplacement(std::move(candidate_state));
    definition.Swap(next);
    this->cache = std::move(cache);
    binary_owner = std::move(owner_bytes);
    const bool first_load = !loaded;
    loaded = true;
    const auto& root = elements.root();
    if (first_load && initial_root_list_count && root->virtual_list && !root->list_items.empty()) {
      // Speculative work. A failing cell remains lazy: the normal viewport
      // request reports its error without turning a valid list load into a failure.
      const bool horizontal = root->list_orientation == "horizontal";
      const auto extent = horizontal ? root->layout.width : root->layout.height;
      if (extent && *extent > 0) {
        const auto limit = std::min(initial_root_list_count, root->list_items.size());
        double covered = 0;
        size_t visible = 0;
        while (visible < limit && covered < *extent) {
          const auto& item = std::get<Value::Object>(root->list_items[visible].storage());
          covered += std::get<double>(
              item.at(horizontal ? "estimatedWidth" : "estimatedHeight").storage());
          ++visible;
        }
        // Keep one adjacent cell ready until UIKit supplies the measured viewport.
        initial_root_list_count = std::min(limit, visible + 1);
      }
      owner.SetListWindow(root->id, 0, initial_root_list_count);
    }
    return "{}";
  }

  std::shared_ptr<const std::string> binary_owner;
  json::Document definition;
  StateStore state;
  Value theme =
      Value(Value::Object{{"color", Value(Value::Object{})}, {"font", Value(Value::Object{})}});
  Cache cache;
  Snapshot current;
  ElementManager elements;
  std::map<std::string, CustomDefinition> custom_components;
  std::map<std::string, std::pair<size_t, size_t>> list_windows;
#ifndef TEMPLATEX_NO_YOGA
  std::unique_ptr<RenderCache> synchronous_layout;
#endif
  uint64_t instance = ++next_instance;
  uint64_t sequence = 0;
  bool loaded = false;

  Value Context(const Value& state, const Value* item, size_t index, const Value* event = nullptr,
                const Value* component_props = nullptr, bool include_data = false) {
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

  Value Resolve(Binding binding, const Value& context, const Cache& expressions, Snapshot& out,
                const Value* component_props, const std::set<size_t>* affected,
                const PropertyDefinition* override_property = nullptr) {
    binding.component_props = component_props ? *component_props : Value();
    if (binding.property && binding.property->id == PropertyId::kItems && !component_props) {
      auto compiled = expressions.expressions.find(Source(*binding.source));
      if (compiled != expressions.expressions.end()) {
        const auto& path = compiled->second->StaticMemberPath();
        if (path.size() == 2 && path.front() == "data") {
          const auto& data = std::get<Value::Object>(
              std::get<Value::Object>(context.storage()).at("data").storage());
          auto it = data.find(path[1]);
          if (it == data.end()) {
            Fail("MissingError: missing list items");
          }
          ++expressions.evaluations;
          binding.reads.push_back("/data/" + Pointer(path[1]));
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

  static Value ListMetadata(const std::string& list_id, const ListModel& model,
                            const Value::Object& obj, const std::string& id) {
    if (id.empty() || id.find('/') != std::string::npos) {
      Fail("invalid list item key");
    }
    auto type = obj.find("type");
    auto type_name =
        type == obj.end() ? nullptr : std::get_if<std::string>(&type->second.storage());
    if (!type_name || type_name->empty() || type_name->find('/') != std::string::npos) {
      Fail("list item type must be nonempty string without slash");
    }
    auto cell = Field(*model.cells, type_name->c_str());
    if (!cell) {
      Fail("unknown list cell type: " + *type_name);
    }
    auto prefix = list_id + "/" + id + "/" + *type_name + "/";
    Keys(*cell, {"component", "props"});
    auto component_name = Text(*cell, "component");
    auto definition = model.composites ? Field(*model.composites, component_name.c_str()) : nullptr;
    if (!definition) {
      Fail("unknown composite component: " + component_name);
    }
    auto component_root = Field(*definition, "root");
    auto root_id = Text(*component_root, "id");
    auto root_style = Field(*component_root, "style");
    auto estimated_dimension = [&](const char* name) {
      auto value = root_style && root_style->IsObject() ? Field(*root_style, name) : nullptr;
      return value && value->IsNumber() && value->GetDouble() > 0 ? value->GetDouble() : 44.0;
    };
    auto full_span_it = obj.find("fullSpan");
    const bool full_span = full_span_it != obj.end() &&
                           std::holds_alternative<bool>(full_span_it->second.storage()) &&
                           std::get<bool>(full_span_it->second.storage());
    Value::Object meta{{"id", Value(prefix + "cell/" + root_id)},
                       {"key", Value(id)},
                       {"type", Value(*type_name)},
                       {"estimatedHeight", Value(estimated_dimension("height"))},
                       {"estimatedWidth", Value(estimated_dimension("width"))}};
    if (full_span) {
      meta.emplace("fullSpan", Value(true));
    }
    return Value(std::move(meta));
  }

  static const Value::Array& Rows(const ListModel& model, const Value& state) {
    const auto& value =
        model.field ? std::get<Value::Object>(state.storage()).at(*model.field) : model.rows;
    return std::get<Value::Array>(value.storage());
  }

  std::shared_ptr<Element> BuildListCell(const std::string& list_id, const ListModel& model,
                                         size_t i, const Value& state, const Cache& expressions,
                                         Snapshot& out,
                                         const std::set<size_t>* affected = nullptr) {
    const auto& row = Rows(model, state).at(i);
    const auto& obj = std::get<Value::Object>(row.storage());
    const auto& key = std::get<std::string>(obj.at("key").storage());
    const auto& type = std::get<std::string>(obj.at("type").storage());
    auto cell = Field(*model.cells, type.c_str());
    auto component_name = Text(*cell, "component");
    auto definition = Field(*model.composites, component_name.c_str());
    auto prefix = list_id + "/" + key + "/" + type + "/";
    const auto& stack = model.stack;
    const auto* component_props =
        model.component_props.is_null() ? nullptr : &model.component_props;
    const auto& previous = current.handles;
    if (std::find(stack.begin(), stack.end(), component_name) != stack.end()) {
      Fail("recursive composite component: " + component_name);
    }
    auto parameters = Field(*definition, "props");
    auto supplied = Field(*cell, "props");
    if (supplied && !supplied->IsObject()) {
      Fail("component props must be object");
    }
    Value::Object values;
    const auto parent_context = Context(state, &row, i, nullptr, component_props);
    if (parameters) {
      for (auto p = parameters->MemberBegin(); p != parameters->MemberEnd(); ++p) {
        auto name = String(p->name);
        auto source = supplied ? Field(*supplied, name.c_str()) : nullptr;
        if (!source) {
          Fail("missing component prop: " + component_name + "." + name);
        }
        auto value = Resolve({prefix + "cell", nullptr, source, row, i, true}, parent_context,
                             expressions, out, component_props, affected);
        auto expected = String(p->value);
        if (!MatchesType(value, expected)) {
          Fail("component prop " + component_name + "." + name + " must be " + expected);
        }
        values.emplace(std::move(name), std::move(value));
      }
    }
    if (supplied) {
      for (auto p = supplied->MemberBegin(); p != supplied->MemberEnd(); ++p) {
        if (!parameters || !parameters->HasMember(p->name)) {
          Fail("unknown component prop: " + component_name + "." + String(p->name));
        }
      }
    }
    auto next_stack = stack;
    next_stack.push_back(component_name);
    Value scope(std::move(values));
    return Build(*Field(*definition, "root"), model.composites, state, expressions, out, previous,
                 &row, i, prefix + "cell/", model.depth + 1, &scope, std::move(next_stack),
                 affected);
  }

  std::shared_ptr<Element> Build(const J& def, const J* composites, const Value& state,
                                 const Cache& expressions, Snapshot& out,
                                 const std::map<std::string, std::string>& previous,
                                 const Value* item = nullptr, size_t index = 0,
                                 std::string prefix = {}, size_t depth = 0,
                                 const Value* component_props = nullptr,
                                 std::vector<std::string> stack = {},
                                 const std::set<size_t>* affected = nullptr) {
    if (depth > 32 || out.ids.size() >= 1000) {
      Fail("template node budget exceeded");
    }

    auto type_name = Text(def, "type");
    if (type_name == "Component") {
      Keys(def, {"id", "type", "component", "props", "style"});
    } else {
      Keys(def, {"id", "type", "props", "style", "events", "children", "template", "cells"});
    }
    auto local = Text(def, "id");
    if (local.empty() || local.find('/') != std::string::npos) {
      Fail("node id must be nonempty and contain no slash");
    }

    if (type_name == "Component") {
      auto name = Text(def, "component");
      if (!composites || name.empty()) {
        Fail("component reference requires template.components");
      }
      auto definition = Field(*composites, name.c_str());
      if (!definition) {
        Fail("unknown composite component: " + name);
      }
      if (std::find(stack.begin(), stack.end(), name) != stack.end()) {
        Fail("recursive composite component: " + name);
      }
      stack.push_back(name);
      auto parameters = Field(*definition, "props");
      auto supplied = Field(def, "props");
      if (supplied && !supplied->IsObject()) {
        Fail("component props must be object");
      }
      Value::Object values;
      const auto parent_context = Context(state, item, index, nullptr, component_props);
      if (parameters) {
        for (auto i = parameters->MemberBegin(); i != parameters->MemberEnd(); ++i) {
          auto key = String(i->name);
          auto source = supplied ? Field(*supplied, key.c_str()) : nullptr;
          if (!source) {
            Fail("missing component prop: " + name + "." + key);
          }
          auto value = Resolve(
              {prefix + local, nullptr, source, item ? *item : Value(), index, item != nullptr},
              parent_context, expressions, out, component_props, affected);
          // Component inputs trigger a candidate subtree only when their actual
          // data dependencies change; unrelated state never reevaluates it.
          auto expected = String(i->value);
          if (!MatchesType(value, expected)) {
            Fail("component prop " + name + "." + key + " must be " + expected);
          }
          values.emplace(std::move(key), std::move(value));
        }
      }
      if (supplied) {
        for (auto i = supplied->MemberBegin(); i != supplied->MemberEnd(); ++i) {
          if (!parameters || !parameters->HasMember(i->name)) {
            Fail("unknown component prop: " + name + "." + String(i->name));
          }
        }
      }

      Value scope(std::move(values));
      auto node =
          Build(*Field(*definition, "root"), composites, state, expressions, out, previous, item,
                index, prefix + local + "/", depth + 1, &scope, std::move(stack), affected);
      if (auto style = Field(def, "style")) {
        if (!style->IsObject()) {
          Fail("component style must be object");
        }
        auto* entry = node.get();
        for (auto i = style->MemberBegin(); i != style->MemberEnd(); ++i) {
          auto key = String(i->name);
          auto property = FindProperty(node->type, PropertyDomain::kStyle, key);
          if (!property) {
            Fail("component root style." + key + " is unsupported");
          }
          auto value = Resolve(
              {prefix + local, nullptr, &i->value, item ? *item : Value(), index, item != nullptr},
              parent_context, expressions, out, component_props, affected, property);
          std::string error;
          if (!ValidateProperty(*property, value, &error)) {
            Fail("component root style." + key + " " + error);
          }
          auto status = entry->ApplyProperty(PropertyDomain::kStyle, key, value);
          if (!status.ok()) {
            Fail("component root style." + key + " " + status.message());
          }
        }
      }
      return node;
    }

    auto result = std::make_shared<Element>();
    auto& node = *result;
    node.id = prefix + local;
    if (!out.ids.insert(node.id).second) {
      Fail("duplicate node id");
    }

    auto component = FindComponent(type_name);
    auto custom = custom_components.find(type_name);
    if (!component && custom == custom_components.end()) {
      Fail("unsupported component: " + type_name);
    }
    if (component && component->support == ComponentSupport::kPlaceholder) {
      Fail("component not implemented: " + type_name);
    }
    for (const auto* field : {"template", "cells"}) {
      if (Field(def, field) && !CatalogSupportsNodeField(type_name, field)) {
        Fail(std::string(field) + " is only supported on List");
      }
    }

    node.type = component ? component->type : ComponentType::kCustom;
    bool text = node.type == ComponentType::kText;
    bool button = node.type == ComponentType::kButton;
    bool list = node.type == ComponentType::kList;
    bool image = node.type == ComponentType::kImage;
    bool card = node.type == ComponentType::kCard;
    bool is_custom = node.type == ComponentType::kCustom;
    node.layout.scroll_container = node.type == ComponentType::kScroll;
    const Value context = Context(state, item, index, nullptr, component_props);
    auto& entry = node;
    if (is_custom) {
      entry.custom_type = type_name;
    }

    auto props = Field(def, "props");
    Value items_value;
    bool has_items = false;
    if (props) {
      if (!props->IsObject()) {
        Fail(node.id + ".props must be object");
      }
      for (auto i = props->MemberBegin(); i != props->MemberEnd(); ++i) {
        auto name = String(i->name);
        if (is_custom) {
          auto definition = custom->second.props.find(name);
          if (definition == custom->second.props.end()) {
            Fail(node.id + ".props." + name + " is unsupported");
          }
          const auto& expected = definition->second;
          auto value = Resolve({node.id, nullptr, &i->value, item ? *item : Value(), index,
                                item != nullptr, name, expected},
                               context, expressions, out, component_props, affected);
          if (!MatchesType(value, expected)) {
            Fail(node.id + ".props." + name + " must be " + expected);
          }
          entry.custom_props.emplace(name, std::move(value));
          continue;
        }
        auto property = FindProperty(node.type, PropertyDomain::kProps, name);
        if (!property) {
          Fail(node.id + ".props." + name + " is unsupported");
        }
        auto value =
            Resolve({node.id, property, &i->value, item ? *item : Value(), index, item != nullptr},
                    context, expressions, out, component_props, affected);
        std::string error;
        if (!ValidateProperty(*property, value, &error)) {
          Fail(node.id + ".props." + name + " " + error);
        }
        if (node.type == ComponentType::kDivider || node.type == ComponentType::kSwitch ||
            node.type == ComponentType::kSlider || node.type == ComponentType::kTabs) {
          auto status = entry.ApplyProperty(PropertyDomain::kProps, name, value);
          if (!status.ok()) {
            Fail(node.id + ".props." + name + " " + status.message());
          }
          continue;
        }
        switch (property->id) {
          case PropertyId::kChecked:
            entry.checked = std::get<bool>(value.storage());
            break;
          case PropertyId::kIndeterminate:
            entry.indeterminate = std::get<bool>(value.storage());
            break;
          case PropertyId::kShape:
            entry.shape = std::get<std::string>(value.storage());
            break;
          case PropertyId::kValue:
            entry.value = std::get<std::string>(value.storage());
            break;
          case PropertyId::kReadOnly:
            entry.read_only = std::get<bool>(value.storage());
            break;
          case PropertyId::kText:
            entry.text = std::get<std::string>(value.storage());
            break;
          case PropertyId::kDisabled:
            entry.disabled = std::get<bool>(value.storage());
            break;
          case PropertyId::kSpans:
            entry.RichSpans().Assign(value);
            break;
          case PropertyId::kItems:
            items_value = std::move(value);
            has_items = true;
            break;
          case PropertyId::kScrollBarEnable:
            entry.scroll_bar_enable = std::get<bool>(value.storage());
            break;
          case PropertyId::kOrientation:
            if (std::get<std::string>(value.storage()) != "vertical" &&
                std::get<std::string>(value.storage()) != "horizontal") {
              Fail(node.id + ".props.orientation must be vertical or horizontal");
            }
            entry.list_orientation = std::get<std::string>(value.storage());
            break;
          case PropertyId::kSpanCount:
            entry.span_count = std::max(1, static_cast<int>(std::get<double>(value.storage())));
            break;
          case PropertyId::kUrl:
            entry.url = std::get<std::string>(value.storage());
            break;
          case PropertyId::kDescription:
            entry.description = std::get<std::string>(value.storage());
            break;
          case PropertyId::kFit:
            entry.fit = std::get<std::string>(value.storage());
            break;
          case PropertyId::kSrc:
            entry.url = std::get<std::string>(value.storage());
            break;
          case PropertyId::kMode:
            entry.fit = FitFromMode(std::get<std::string>(value.storage()));
            break;
          case PropertyId::kPlaceholder:
            entry.placeholder = std::get<std::string>(value.storage());
            break;
          default:
            Fail("invalid prop registration");
        }
      }
    }
    if (node.type == ComponentType::kRichText && (!props || !Field(*props, "spans"))) {
      Fail(node.id + ".props.spans is required");
    }
    if ((text || button) && (!props || !Field(*props, "text"))) {
      Fail(node.id + ".props.text is required");
    }
    if (image && (!props || (!Field(*props, "url") && !Field(*props, "src")))) {
      Fail(node.id + ".props.url or src is required");
    }
    if (image && props &&
        ((Field(*props, "url") && Field(*props, "src")) ||
         (Field(*props, "fit") && Field(*props, "mode")))) {
      Fail(node.id + ".props has duplicate image aliases");
    }
    node.layout.flex_shrink = 0;
    node.layout.flex_direction =
        node.type == ComponentType::kRow || ((list || node.type == ComponentType::kScroll) &&
                                             entry.list_orientation == "horizontal")
            ? FlexDirection::kRow
            : FlexDirection::kColumn;
    if (node.type == ComponentType::kDivider) {
      if (props && Field(*props, "orientation") && Field(*props, "axis")) {
        Fail("duplicate divider axis");
      }
      node.ResolveDividerSize();
    } else if (node.type == ComponentType::kSwitch) {
      node.layout.width = 51;
      node.layout.height = 32;
    } else if (node.type == ComponentType::kSlider) {
      node.layout.height = 32;
    }
    if (node.type == ComponentType::kCheckBox) {
      node.layout.width = 20;
      node.layout.height = 20;
    }
    if (button) {
      node.layout.height = 44;
    }
    if (card) {
      node.layout.padding = 16;
    }

    if (auto style = Field(def, "style")) {
      if (!style->IsObject()) {
        Fail(node.id + ".style must be object");
      }
      for (auto i = style->MemberBegin(); i != style->MemberEnd(); ++i) {
        auto name = String(i->name);
        auto property = FindProperty(node.type, PropertyDomain::kStyle, name);
        if (!property) {
          Fail(node.id + ".style." + name + " is unsupported");
        }
        auto value =
            Resolve({node.id, property, &i->value, item ? *item : Value(), index, item != nullptr},
                    context, expressions, out, component_props, affected);
        std::string error;
        if (!ValidateProperty(*property, value, &error)) {
          Fail(node.id + ".style." + name + " " + error);
        }
        auto status = entry.ApplyProperty(PropertyDomain::kStyle, name, value);
        if (!status.ok()) {
          Fail(node.id + ".style." + name + " " + status.message());
        }
      }
    }
    if (is_custom && !custom->second.can_have_children && !node.layout.height &&
        !node.layout.aspect_ratio) {
      Fail(node.id + " custom component requires style.height or style.aspectRatio");
    }

    if (auto events = Field(def, "events")) {
      Keys(*events, {"press", "longPress", "load", "error", "input", "change", "changeEnd"});
      for (const auto& member : events->GetObject()) {
        auto name = String(member.name);
        bool gesture = IsGestureEvent(name);
        if (!FindEvent(node.type, name) &&
            !(gesture && is_custom && custom->second.catalog_component)) {
          Fail(node.id + ".events." + name + " is unsupported");
        }
        auto listener = ReadListener(member.value, gesture, true);
        auto capture = Field(member.value, "capture");
        const auto key = name == "press" ? node.id : node.id + "/" + name + "/";
        auto old = previous.find(key);
        auto handle = old == previous.end()
                          ? std::to_string(instance) + ":" + std::to_string(++sequence)
                          : old->second;
        if (name == "press") {
          entry.action = handle;
        } else if (name == "longPress") {
          entry.long_press_action = handle;
        } else if (name == "change") {
          entry.change_action = handle;
        } else if (name == "changeEnd") {
          entry.MutableControls().change_end_action = handle;
        } else if (name == "input") {
          entry.input_action = handle;
        } else if (name == "load") {
          entry.load_action = handle;
        } else {
          entry.error_action = handle;
        }
        out.handles.emplace(key, handle);
        EventBinding event{name,
                           node.id,
                           listener,
                           capture ? ReadListener(*capture, true, false) : Listener{},
                           item ? *item : Value(),
                           index,
                           item != nullptr,
                           component_props ? *component_props : Value()};
        out.events.emplace(handle, std::move(event));
      }
    }

    if (list) {
      auto model = Field(def, "template");
      auto cells = Field(def, "cells");
      node.virtual_list = cells != nullptr;
      if (!has_items || (model == nullptr) == (cells == nullptr) || Field(def, "children")) {
        Fail("List requires props.items and exactly one of template or cells, no children");
      }
      if (cells && (!cells->IsObject() || cells->MemberCount() == 0 || cells->MemberCount() > 64)) {
        Fail("List cells must be a nonempty object (max 64)");
      }
      auto array = std::get_if<Value::Array>(&items_value.storage());
      if (!array || (model && array->size() > 100) || array->size() > 10000) {
        Fail("List items must evaluate to array (max 100 legacy, 10000 virtual)");
      }
      std::shared_ptr<ListModel> list_model;
      if (cells) {
        list_model = std::make_shared<ListModel>();
        list_model->cells = cells;
        list_model->composites = composites;
        const auto it = expressions.expressions.find(Source(*Field(*props, "items")));
        if (!component_props && it != expressions.expressions.end()) {
          const auto& path = it->second->StaticMemberPath();
          if (path.size() == 2 && path.front() == "data") {
            list_model->field = path[1];
          }
        }
        if (!list_model->field) {
          list_model->rows = items_value;
        }
        list_model->component_props = component_props ? *component_props : Value();
        list_model->stack = stack;
        list_model->depth = depth;
        out.lists.emplace(node.id, list_model);
      }
      auto previous_model = current.lists.find(node.id);
      const bool reuse_metadata = out.edit && list_model && list_model->field &&
                                  previous_model != current.lists.end() &&
                                  previous_model->second->cells == cells &&
                                  previous_model->second->field == list_model->field;
      if (reuse_metadata) {
        node.list_items = elements.Find(node.id)->list_items;
        if (*list_model->field == out.edit->field) {
          const size_t i = out.edit->position;
          auto metadata = ListMetadata(
              node.id, *list_model, std::get<Value::Object>((*array)[i].storage()), out.edit->key);
          if (out.edit->insert) {
            auto& items = node.list_items.Write();
            items.insert(items.begin() + i, std::move(metadata));
          } else if (node.list_items[i] != metadata) {
            node.list_items.Write()[i] = std::move(metadata);
          }
        }
      } else {
        std::set<std::string> keys;
        for (size_t i = 0; i < array->size(); ++i) {
          auto& row = (*array)[i];
          auto obj = std::get_if<Value::Object>(&row.storage());
          if (!obj) {
            Fail("list item must be object");
          }
          auto key = obj->find(cells ? "key" : "id");
          auto id = key == obj->end() ? nullptr : std::get_if<std::string>(&key->second.storage());
          if (!id || id->empty() || id->find('/') != std::string::npos) {
            Fail("item key must be nonempty string without slash");
          }
          if (!keys.insert(*id).second) {
            Fail("duplicate list item key: " + *id);
          }
          auto prefix = node.id + "/" + *id + "/";
          if (model) {
            node.children.push_back(Build(*model, composites, state, expressions, out, previous,
                                          &row, i, prefix, depth + 1, component_props, stack,
                                          affected));
            continue;
          }
          node.list_items.Write().push_back(ListMetadata(node.id, *list_model, *obj, *id));
        }
      }
      auto window = list_windows.find(node.id);
      if (list_model && window != list_windows.end()) {
        auto [first, count] = window->second;
        for (size_t i = first; i < array->size() && i - first < count; ++i) {
          node.children.push_back(
              BuildListCell(node.id, *list_model, i, state, expressions, out, affected));
        }
      }
    } else {
      if (Field(def, "template")) {
        Fail("template is only supported on List");
      }
      if (Field(def, "cells")) {
        Fail("cells is only supported on List");
      }
      if (auto children = Field(def, "children")) {
        if (!children->IsArray() ||
            !(component ? component->can_have_children : custom->second.can_have_children)) {
          Fail("invalid children");
        }
        for (auto& child : children->GetArray()) {
          node.children.push_back(Build(child, composites, state, expressions, out, previous, item,
                                        index, prefix, depth + 1, component_props, stack,
                                        affected));
        }
      }
      if (node.type == ComponentType::kScroll && node.children.size() != 1) {
        Fail(node.id + " Scroll requires exactly one content child");
      }
      if (card && node.children.size() != 1) {
        Fail(node.id + " Card requires exactly one child");
      }
    }

    for (auto& child : node.children) {
      child->parent = &node;
    }
    return result;
  }

  Snapshot BuildTree(const J& def, const Value& state, const Cache& expressions, bool preserve,
                     const std::set<size_t>* affected = nullptr, const RowEdit* edit = nullptr) {
    Keys(def, {"root", "components"});
    if (!std::holds_alternative<Value::Object>(state.storage()) || !Field(def, "root")) {
      Fail("template.root and object data required");
    }
    auto composites = Field(def, "components");
    if (composites) {
      if (!composites->IsObject() || composites->MemberCount() > 64) {
        Fail("template.components must be object (max 64)");
      }
      for (auto i = composites->MemberBegin(); i != composites->MemberEnd(); ++i) {
        auto name = String(i->name);
        if (!ValidTypeName(name) || name == "Component" || FindComponent(name) ||
            IsCatalogPlatformComponent(name) || custom_components.contains(name)) {
          Fail("invalid composite component name: " + name);
        }
        Keys(i->value, {"props", "root"});
        auto root = Field(i->value, "root");
        if (!root || !root->IsObject()) {
          Fail("component root must be object: " + name);
        }
        auto props = Field(i->value, "props");
        if (props) {
          if (!props->IsObject() || props->MemberCount() > 64) {
            Fail("component props must be object (max 64)");
          }
          for (auto p = props->MemberBegin(); p != props->MemberEnd(); ++p) {
            auto key = String(p->name);
            if (!ValidTypeName(key) || !p->value.IsString()) {
              Fail("invalid component prop definition");
            }
            auto type = String(p->value);
            if (type != "string" && type != "number" && type != "boolean" && type != "object" &&
                type != "array") {
              Fail("unsupported component prop type: " + type);
            }
          }
        }
      }
    }
    Snapshot result;
    result.edit = edit;
    const std::map<std::string, std::string> empty;
    result.root =
        Build(def["root"], composites, state, expressions, result,
              preserve ? current.handles : empty, nullptr, 0, {}, 0, nullptr, {}, affected);
    result.edit = nullptr;
    return result;
  }

  void Publish(Snapshot candidate, bool reuse) {
    auto status = elements.Apply(candidate.root, reuse);
    if (!status.ok()) {
      Fail(status.message());
    }
    // ElementManager is the only owner of the active tree. Snapshot carries
    // candidate nodes only while validating a structural update.
    candidate.root.reset();
    candidate.ids.clear();
    current = std::move(candidate);
  }

  void RefreshRow(const std::string& field, const std::string& key, size_t position, bool insert,
                  const Value& old) {
    const auto affected = current.dependencies.ConsumersFor("/data/" + Pointer(field));
    if (affected.empty()) {
      return;
    }
    const auto& binding = current.bindings[*affected.begin()];
    auto found = current.lists.find(binding.id);
    if (affected.size() != 1 || !binding.property || binding.property->id != PropertyId::kItems ||
        found == current.lists.end() || found->second->field != field) {
      // Arbitrary expressions can consume the edited field outside a cell.
      const RowEdit edit{field, key, position, insert};
      Publish(BuildTree(definition, state.root(), cache, true, &affected, &edit), true);
      return;
    }
    const auto& name = found->first;
    const auto& model = *found->second;
    const auto& rows = Rows(model, state.root());
    if (rows.size() > 10000) {
      Fail("virtual list exceeds 10000 rows");
    }
    if (!insert && rows[position] == old) {
      return;
    }
    const auto& obj = std::get<Value::Object>(rows[position].storage());
    auto metadata = ListMetadata(name, model, obj, key);
    auto* list = elements.Find(name);
    const auto prefix = name + "/" + key + "/";
    auto children = list->children;
    std::vector<size_t> rebuild;
    std::set<std::string> removed;
    const auto window = list_windows.find(name);
    if (insert) {
      children.clear();
      if (window != list_windows.end()) {
        auto [first, count] = window->second;
        for (size_t i = std::min(first, rows.size()); i < rows.size() && i - first < count; ++i) {
          if (i < position) {
            const auto& id = std::get<Value::Object>(list->list_items[i].storage()).at("id");
            const auto it =
                std::find_if(list->children.begin(), list->children.end(), [&](const auto& child) {
                  return child->id == std::get<std::string>(id.storage());
                });
            if (it != list->children.end()) {
              children.push_back(*it);
              continue;
            }
          }
          rebuild.push_back(i);
        }
      }
      for (const auto& child : list->children) {
        if (std::find(children.begin(), children.end(), child) == children.end()) {
          auto end = child->id.find('/', name.size() + 1);
          removed.insert(child->id.substr(0, end + 1));
        }
      }
    } else {
      auto cached = std::find_if(children.begin(), children.end(),
                                 [&](const auto& child) { return child->id.starts_with(prefix); });
      if (cached != children.end()) {
        removed.insert(prefix);
        if (window != list_windows.end() && position >= window->second.first &&
            position - window->second.first < window->second.second) {
          rebuild.push_back(position);
        } else {
          children.erase(cached);
        }
      }
    }
    if (!removed.empty() || !rebuild.empty()) {
      Snapshot candidate = current;
      candidate.Keep([&](const std::string& id) {
        return std::none_of(removed.begin(), removed.end(),
                            [&](const auto& root) { return id.starts_with(root); });
      });
      for (auto i : rebuild) {
        auto child = BuildListCell(name, model, i, state.root(), cache, candidate, &affected);
        if (insert) {
          children.push_back(std::move(child));
        } else {
          *std::find_if(children.begin(), children.end(), [&](const auto& node) {
            return node->id.starts_with(prefix);
          }) = std::move(child);
        }
      }
      const auto status = elements.ReplaceChildren(name, children);
      if (!status.ok()) {
        Fail(status.message());
      }
      candidate.ids.clear();
      current = std::move(candidate);
    }
    elements.EditListMetadata(*list, position, insert, std::move(metadata));
  }

  void ExecuteActions(const J& steps, const std::string& key, const Value& event,
                      const EventBinding& target, Value::Array& actions) {
    for (const auto& step : steps.GetArray()) {
      auto found = current.events.find(key);
      // A preceding step may remove its own row. Remaining steps still see data and event.
      const auto* binding = found == current.events.end() ? nullptr : &found->second;
      auto scope = Context(
          state.root(), binding && binding->has_item ? &binding->item : nullptr,
          binding ? binding->index : 0, &event,
          binding && !binding->component_props.is_null() ? &binding->component_props : nullptr,
          true);
      if (auto when = Field(step, "when")) {
        auto value = Evaluate(*when, scope, cache);
        auto flag = std::get_if<bool>(&value.storage());
        if (!flag) {
          Fail("when must evaluate to boolean");
        }
        if (!*flag) {
          continue;
        }
      }
      auto params = Field(step, "params");
      auto value = params ? Evaluate(*params, scope, cache) : Value(Value::Object{});
      scope = Value();  // Release the state snapshot before an indexed in-place edit.
      if (!std::holds_alternative<Value::Object>(value.storage())) {
        Fail("params must evaluate to object");
      }
      auto type = Text(step, "type");
      if (type == "setState") {
        PatchValues(value);
      } else {
        json::Document doc;
        auto json = ToJson(value, doc.GetAllocator());
        if (type == "editList") {
          EditList(json);
        } else {
          actions.emplace_back(Value::Object{{"type", Value(type)},
                                             {"params_json", Value(Encode(json))},
                                             {"target_id", Value(target.target_id)},
                                             {"event_type", Value(target.name)}});
        }
      }
    }
  }

  void EditList(const J& edit) {
    if (!loaded) {
      Fail("load a template before editing a list");
    }
    Keys(edit, {"field", "replace", "insert", "before"});
    const auto field = Text(edit, "field");
    if (field.empty()) {
      Fail("list edit requires a nonempty field");
    }
    const auto* insert = Field(edit, "insert");
    const auto* replace = Field(edit, "replace");
    const auto* before = Field(edit, "before");
    if ((insert == nullptr) == (replace == nullptr) ||
        (before && (!insert || !before->IsString()))) {
      Fail("expected one replacement or insertion with optional before key");
    }
    const auto& row = insert ? *insert : *replace;
    if (!row.IsObject()) {
      Fail("list edit requires a row object");
    }
    const auto key = Text(row, "key");
    if (key.empty()) {
      Fail("list edit requires a nonempty key");
    }
    auto status = state.EditRow(field, key, ValueFromJson(row), insert != nullptr,
                                before ? std::optional(String(*before)) : std::nullopt,
                                [&](size_t position, const Value& old) {
                                  try {
                                    RefreshRow(field, key, position, insert != nullptr, old);
                                    return Status::Ok();
                                  } catch (const Failure& failure) {
                                    return Status::InvalidArgument(failure.message);
                                  } catch (...) {
                                    return Status::Internal("internal list edit failure");
                                  }
                                });
    if (!status.ok()) {
      Fail(status.message());
    }
  }

  void Patch(const J& patch) {
    if (!loaded || !patch.IsObject()) {
      Fail("data patch must be object on loaded instance");
    }
    auto values = ValueFromJson(patch);
    PatchValues(values);
  }

  void PatchValues(const Value& values) {
    Value next;
    auto status = state.PreparePatch(values, &next);
    if (!status.ok()) {
      Fail(status.message());
    }
    std::set<std::string> changed;
    for (const auto& [name, value] : std::get<Value::Object>(values.storage())) {
      auto old = state.ReadTopLevel(name);
      if (!old || *old != value) {
        changed.insert("/data/" + Pointer(name));
      }
    }
    RefreshBindings(std::move(next), changed);
  }

  void RefreshBindings(Value next, const std::set<std::string>& changed) {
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
      auto snapshot = BuildTree(definition, next, cache, true, &affected);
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
          cache, &reads);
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
    std::map<std::string, ElementData> node_updates;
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
};

TemplateAssembler::TemplateAssembler() : impl_(std::make_unique<Impl>()) {}

TemplateAssembler::~TemplateAssembler() = default;

const Element* TemplateAssembler::FindElement(std::string_view id) const {
  return impl_->elements.Find(id);
}

ElementManager::Statistics TemplateAssembler::NodeStatistics() const {
  return impl_->elements.statistics();
}

size_t TemplateAssembler::BindingEvaluations() const { return impl_->cache.evaluations; }

MutationBatch TemplateAssembler::TakeMutations() { return impl_->elements.TakeMutations(); }

std::string TemplateAssembler::UpdateTheme(std::string_view input) {
  try {
    auto snapshot = Parse(input);
    Keys(snapshot, {"color", "font"});
    for (const auto* group : {"color", "font"}) {
      auto entries = Field(snapshot, group);
      if (!entries || !entries->IsObject() || entries->MemberCount() > 256) {
        Fail(std::string("theme.") + group + " must be object (max 256 tokens)");
      }
      for (auto i = entries->MemberBegin(); i != entries->MemberEnd(); ++i) {
        if (String(i->name).empty() || String(i->name).size() > 64) {
          Fail("invalid theme token name");
        }
        if (std::string_view(group) == "color") {
          auto property = FindProperty(ComponentType::kText, PropertyDomain::kStyle, "color");
          std::string error;
          if (!ValidateProperty(*property, ValueFromJson(i->value), &error)) {
            Fail("theme.color " + error);
          }
        } else {
          Keys(i->value, {"fontSize", "fontWeight", "lineHeight"});
          if (!Field(i->value, "fontSize") || !Field(i->value, "fontWeight")) {
            Fail("theme.font requires fontSize and fontWeight");
          }
          for (auto f = i->value.MemberBegin(); f != i->value.MemberEnd(); ++f) {
            auto property =
                FindProperty(ComponentType::kText, PropertyDomain::kStyle, String(f->name));
            std::string error;
            if (!property || !ValidateProperty(*property, ValueFromJson(f->value), &error)) {
              Fail("theme.font " + error);
            }
          }
        }
      }
    }
    auto next = ValueFromJson(snapshot);
    if (next == impl_->theme) {
      return "{}";
    }
    std::set<std::string> changed;
    const auto& old_groups = std::get<Value::Object>(impl_->theme.storage());
    for (const auto& [group, value] : std::get<Value::Object>(next.storage())) {
      const auto& old = std::get<Value::Object>(old_groups.at(group).storage());
      const auto& entries = std::get<Value::Object>(value.storage());
      for (const auto& [key, token] : entries) {
        auto prior = old.find(key);
        if (prior == old.end() || prior->second != token) {
          changed.insert("/theme/" + group + "/" + Pointer(key));
        }
      }
      for (const auto& [key, token] : old) {
        if (!entries.contains(key)) {
          changed.insert("/theme/" + group + "/" + Pointer(key));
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

std::string TemplateAssembler::RegisterComponent(std::string_view input) {
  try {
    if (impl_->loaded) {
      Fail("register components before load");
    }
    auto manifest = Parse(input);
    Keys(manifest, {"name", "props", "children"});
    auto name = Text(manifest, "name");
    if (!ValidTypeName(name) || name == "Component") {
      Fail("invalid custom component name");
    }
    if (FindComponent(name) || impl_->custom_components.contains(name)) {
      Fail("component name already registered: " + name);
    }
    auto props = Field(manifest, "props");
    if (!props || !props->IsObject() || props->MemberCount() > 64) {
      Fail("custom component props must be object (max 64)");
    }
    const bool catalog_component = IsCatalogPlatformComponent(name);
    auto children = Field(manifest, "children");
    if (children && !children->IsBool()) {
      Fail("component children must be boolean");
    }
    const bool can_have_children = children && children->GetBool();
    if (catalog_component && can_have_children != CatalogPlatformChildren(name)) {
      Fail("catalog component child contract mismatch: " + name);
    }
    if (!catalog_component && can_have_children) {
      Fail("custom component children require a catalog entry");
    }
    if (catalog_component && props->MemberCount() != CatalogPlatformPropCount(name)) {
      Fail("catalog component prop signature mismatch: " + name);
    }
    CustomDefinition definition;
    definition.can_have_children = can_have_children;
    definition.catalog_component = catalog_component;
    for (auto i = props->MemberBegin(); i != props->MemberEnd(); ++i) {
      auto key = String(i->name);
      if (key.empty() || key.size() > 64 || !i->value.IsString()) {
        Fail("invalid custom prop definition");
      }
      auto type = String(i->value);
      if (type != "string" && type != "number" && type != "boolean" && type != "object" &&
          type != "array") {
        Fail("unsupported custom prop type: " + type);
      }
      if (catalog_component) {
        auto expected = CatalogPlatformPropType(name, key);
        if (!expected || *expected != type) {
          Fail("catalog component prop signature mismatch: " + name + "." + key);
        }
      }
      definition.props.emplace(std::move(key), std::move(type));
    }
    if (impl_->custom_components.size() >= 64) {
      Fail("custom component budget exceeded");
    }
    impl_->custom_components.emplace(std::move(name), std::move(definition));
    return "{}";
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal registration failure");
  }
}

std::string TemplateAssembler::Load(std::string_view input) { return Load(input, 0); }

std::string TemplateAssembler::Load(std::string_view input, size_t initial_root_list_count) {
  try {
    auto envelope = Parse(input, true);
    Keys(envelope, {"template", "data"});
    auto def = Field(envelope, "template");
    auto data = Field(envelope, "data");
    if (!def || !data) {
      Fail("load requires separate template and data");
    }
    size_t template_nodes = 0;
    Validate(*def, template_nodes);
    json::Document next;
    next.CopyFrom(*def, next.GetAllocator());
    Cache cache;
    CompileValues(next, cache);
    auto state = ValueFromJson(*data);
    return impl_->Install(*this, next, std::move(cache), state, initial_root_list_count, {});
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal load failure");
  }
}

std::string TemplateAssembler::LoadBinary(std::string_view bytes, std::string_view data,
                                          size_t count) {
  try {
    if (bytes.size() > 4 * kMaxJsonBytes) {
      Fail("TXB exceeds byte limit");
    }
    auto owner = std::make_shared<const std::string>(bytes);
    DecodedTemplate decoded;
    auto status = DecodeTemplate(*owner, &decoded);
    if (!status.ok()) {
      Fail(status.message());
    }
    Cache cache;
    cache.expressions = std::move(decoded.expressions);
    for (auto& [key, expr] : cache.expressions) {
      auto reference = ThemeReferenceFromPath(expr->StaticMemberPath());
      if (!reference.keys.empty()) {
        cache.theme_references.emplace(key, std::move(reference));
      }
    }
    auto state = ValueFromJson(Parse(data, true));
    return impl_->Install(*this, decoded.definition, std::move(cache), state, count,
                          std::move(owner));
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal binary load failure");
  }
}

std::string TemplateAssembler::SetListWindow(std::string_view list_id, size_t first, size_t count) {
  try {
    if (!impl_->loaded) {
      Fail("no template loaded");
    }
    auto* list = impl_->elements.Find(list_id);
    if (!list || list->type != ComponentType::kList || !list->virtual_list) {
      Fail("unknown virtual list: " + std::string(list_id));
    }
    if (count > 32) {
      Fail("virtual list window exceeds 32 cells");
    }
    auto name = std::string(list_id);
    auto old = impl_->list_windows.find(name);
    if (old != impl_->list_windows.end() && old->second == std::pair(first, count)) {
      return "{}";
    }
    auto previous = old == impl_->list_windows.end() ? std::optional<std::pair<size_t, size_t>>()
                                                     : std::optional(old->second);
    impl_->list_windows[name] = {first, count};
    try {
      // Window movement never rebuilds instance input or evaluates unrelated
      // bindings. The bounded available-cell pool retains recent keyed cells.
      auto candidate = impl_->current;
      const auto* target = list;
      std::vector<std::shared_ptr<Element>> children;
      const auto& model = *candidate.lists.at(name);
      const auto& old_children = target->children;
      std::map<std::string, std::shared_ptr<Element>> available;
      for (const auto& child : old_children) {
        available.emplace(child->id, child);
      }
      std::set<std::string> retained;
      std::vector<size_t> missing;
      const auto row_count = Impl::Rows(model, impl_->state.root()).size();
      const auto limit = std::min(
          row_count, first > row_count ? row_count : first + std::min(count, row_count - first));
      for (size_t i = std::min(first, row_count); i < limit; ++i) {
        const auto& metadata = std::get<Value::Object>(list->list_items[i].storage());
        const auto& id = std::get<std::string>(metadata.at("id").storage());
        retained.insert(id);
        auto found = available.find(id);
        if (found != available.end()) {
          children.push_back(found->second);
        } else {
          missing.push_back(i);
        }
      }
      // Active cells have priority; a total of 32 roots bounds retained Core,
      // Yoga and native resource ownership independently of the item count.
      for (auto it = old_children.begin(); count != 0 && it != old_children.end(); ++it) {
        if (retained.size() >= 32) {
          break;
        }
        if (retained.insert((*it)->id).second) {
          children.push_back(*it);
        }
      }
      auto keep = [&](const std::string& id) {
        if (!id.starts_with(name + "/")) {
          return true;
        }
        for (const auto& root : retained) {
          const auto prefix = root.substr(0, root.rfind('/') + 1);
          if (id.starts_with(prefix) || id == prefix.substr(0, prefix.size() - 1)) {
            return true;
          }
        }
        return false;
      };
      candidate.Keep(keep);
      candidate.ids.clear();
      std::function<void(const Element&)> collect = [&](const auto& node) {
        candidate.ids.insert(node.id);
        const auto& subtree = &node == target ? children : node.children;
        for (const auto& child : subtree) {
          collect(*child);
        }
      };
      collect(*impl_->elements.root());
      for (auto i : missing) {
        children.push_back(
            impl_->BuildListCell(name, model, i, impl_->state.root(), impl_->cache, candidate));
      }
      const auto status = impl_->elements.ReplaceChildren(name, children);
      if (!status.ok()) {
        Fail(status.message());
      }
      candidate.ids.clear();
      impl_->current = std::move(candidate);
    } catch (...) {
      if (previous) {
        impl_->list_windows[name] = *previous;
      } else {
        impl_->list_windows.erase(name);
      }
      throw;
    }
    return "{}";
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal virtual list failure");
  }
}

std::string TemplateAssembler::ApplyListEdit(std::string_view input) {
  try {
    impl_->EditList(Parse(input));
    return "{}";
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal list edit failure");
  }
}

std::string TemplateAssembler::UpdateData(std::string_view input) {
  try {
    auto patch = Parse(input, true);
    impl_->Patch(patch);
    return "{}";
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal update failure");
  }
}

std::string TemplateAssembler::Dispatch(std::string_view handle, std::string_view payload,
                                        std::string* host_actions) {
  if (host_actions) {
    host_actions->clear();
  }
  try {
    if (!impl_->loaded) {
      Fail("no template loaded");
    }
    if (handle.starts_with("span:")) {
      const auto id = std::string(handle.substr(5));
      const auto* target = impl_->elements.Find(id);
      auto input = Parse(payload);
      auto action = input.IsObject() ? Field(input, "action") : nullptr;
      if (!target || target->type != ComponentType::kRichText || !action || !action->IsString()) {
        Fail("invalid span action");
      }
      for (auto node = target; node; node = node->parent) {
        if (node->layout.display_none) {
          Fail("span target is hidden");
        }
      }
      const auto name = String(*action);
      bool found = false;
      for (const auto& span : target->RichSpans().Get()) {
        const auto& fields = std::get<Value::Object>(span.storage());
        auto it = fields.find("action");
        if (it != fields.end() && it->second == Value(name)) {
          found = true;
          break;
        }
      }
      if (!found) {
        Fail("stale span action");
      }
      Value record(Value::Object{{"type", Value(name)},
                                 {"params_json", Value(std::string("{}"))},
                                 {"target_id", Value(id)},
                                 {"event_type", Value(std::string("spanPress"))}});
      json::Document doc;
      auto batch =
          Encode(ToJson(Value(Value::Object{{"actions", Value(Value::Array{std::move(record)})}}),
                        doc.GetAllocator()));
      if (!host_actions) {
        return batch;
      }
      *host_actions = std::move(batch);
      return "{}";
    }
    auto i = impl_->current.events.find(std::string(handle));
    if (i == impl_->current.events.end()) {
      Fail("stale, disabled or unknown event handle");
    }
    auto event_payload = Parse(payload);
    if (!event_payload.IsObject()) {
      Fail("event payload must be object");
    }
    const auto target_binding = i->second;
    const bool gesture = IsGestureEvent(target_binding.name);
    auto* target = impl_->elements.Find(target_binding.target_id);
    if (!target) {
      Fail("event target missing");
    }
    if (gesture && target->disabled) {
      Fail("event target is disabled");
    }
    if (target->type == ComponentType::kSlider &&
        (target_binding.name == "change" || target_binding.name == "changeEnd")) {
      if (target->disabled) {
        Fail("slider is disabled");
      }
      auto value = Field(event_payload, "value");
      if (!value || !value->IsNumber() || !std::isfinite(value->GetDouble())) {
        Fail("slider payload.value must be a number");
      }
    } else if (target->type == ComponentType::kTabs && target_binding.name == "change") {
      auto index = Field(event_payload, "index");
      if (!index || !index->IsNumber() || !std::isfinite(index->GetDouble())) {
        Fail("tabs payload.index must be a number");
      }
    } else if (target_binding.name == "change") {
      if (target->disabled) {
        Fail("change target is disabled");
      }
      auto checked = Field(event_payload, "checked");
      auto indeterminate = Field(event_payload, "indeterminate");
      if (!checked || !checked->IsBool()) {
        Fail("change payload.checked must be boolean");
      }
      if (indeterminate && !indeterminate->IsBool()) {
        Fail("change payload.indeterminate must be boolean");
      }
    }
    if (target_binding.name == "input" && (target->disabled || target->read_only)) {
      Fail("input target is disabled or read-only");
    }
    if (target_binding.name == "input") {
      auto value = Field(event_payload, "value");
      if (!value || !value->IsString()) {
        Fail("input payload.value must be string");
      }
    }
    std::vector<std::string> path;
    for (auto* node = target; node; node = node->parent) {
      if ((gesture || target_binding.name == "input" || target_binding.name == "change" ||
           target_binding.name == "changeEnd") &&
          node->layout.display_none) {
        Fail("event target is hidden");
      }
      if (gesture && !node->disabled) {
        path.emplace_back(target_binding.name == "press" ? node->action
                                                         : std::string(node->long_press_action));
      } else {
        path.emplace_back();
      }
    }
    Value::Object merged;
    const auto payload_value = ValueFromJson(event_payload);
    Value::Array actions;
    auto flush = [&] {
      if (!merged.empty()) {
        impl_->PatchValues(Value(std::move(merged)));
        merged.clear();
      }
    };
    auto invoke = [&](const std::string& key, bool capture, std::string_view phase) {
      auto found = impl_->current.events.find(key);
      if (found == impl_->current.events.end()) {
        return false;
      }
      const auto binding = found->second;
      auto listener = capture ? binding.capture : binding.listener;
      Value event(Value::Object{{"type", Value(binding.name)},
                                {"payload", payload_value},
                                {"target", Value(target_binding.target_id)},
                                {"currentTarget", Value(binding.target_id)},
                                {"phase", Value(std::string(phase))}});
      if (listener.params) {
        auto context = impl_->Context(
            impl_->state.root(), binding.has_item ? &binding.item : nullptr, binding.index, &event,
            binding.component_props.is_null() ? nullptr : &binding.component_props);
        auto value = Evaluate(*listener.params, context, impl_->cache);
        auto object = std::get_if<Value::Object>(&value.storage());
        if (!object) {
          Fail("event params must evaluate to object");
        }
        for (const auto& [name, entry] : *object) {
          merged[name] = entry;
        }
      }
      if (listener.actions) {
        flush();
        impl_->ExecuteActions(*listener.actions, key, event, target_binding, actions);
      }
      return listener.stop;
    };
    bool stopped = false;
    if (gesture) {
      for (size_t n = path.size(); n > 1 && !stopped; --n) {
        stopped = invoke(path[n - 1], true, "capture");
      }
      if (!stopped) {
        auto captured = invoke(path.front(), true, "target");
        stopped = invoke(path.front(), false, "target") || captured;
      }
      for (size_t n = 1; n < path.size() && !stopped; ++n) {
        stopped = invoke(path[n], false, "bubble");
      }
    } else {
      invoke(std::string(handle), false, "target");
    }
    flush();
    if (!actions.empty()) {
      json::Document doc;
      auto batch = Encode(
          ToJson(Value(Value::Object{{"actions", Value(std::move(actions))}}), doc.GetAllocator()));
      if (!host_actions) {
        return batch;
      }
      *host_actions = std::move(batch);
    }
    return "{}";
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal dispatch failure");
  }
}

std::string TemplateAssembler::RenderTree() const {
  try {
    if (!impl_->loaded) {
      Fail("no template loaded");
    }
    json::StringBuffer buffer;
    json::Writer<json::StringBuffer> writer(buffer);
    auto optional = [&](const char* name, const std::optional<float>& value) {
      if (value) {
        writer.Key(name);
        writer.Double(*value);
      }
    };
    std::function<void(const Element&)> encode = [&](const Element& node) {
      const auto& entry = node;
      auto type = entry.type == ComponentType::kCustom ? std::string_view(entry.custom_type)
                                                       : ComponentName(entry.type);
      writer.StartObject();
      writer.Key("id");
      writer.String(entry.id.data(), entry.id.size());
      writer.Key("type");
      writer.String(type.data(), type.size());
      writer.Key("text");
      writer.String(entry.text.data(), entry.text.size());
      writer.Key("action");
      writer.String(entry.action.data(), entry.action.size());
      if (!entry.long_press_action.empty()) {
        writer.Key("longPressAction");
        writer.String(entry.long_press_action.data(), entry.long_press_action.size());
      }
      writer.Key("disabled");
      writer.Bool(entry.disabled);
      writer.Key("fontSize");
      writer.Double(entry.font_size);
      writer.Key("fontWeight");
      writer.Int(entry.font_weight);
      writer.Key("maxLines");
      writer.Int(entry.max_lines);
      writer.Key("textAlign");
      writer.String(entry.text_align.data(), entry.text_align.size());
      writer.Key("lineHeight");
      writer.Double(entry.line_height);
      writer.Key("letterSpacing");
      writer.Double(entry.letter_spacing);
      if (entry.type == ComponentType::kImage) {
        writer.Key("url");
        writer.String(entry.url.data(), entry.url.size());
        writer.Key("description");
        writer.String(entry.description.data(), entry.description.size());
        writer.Key("fit");
        writer.String(entry.fit.data(), entry.fit.size());
        writer.Key("placeholder");
        writer.String(entry.placeholder.data(), entry.placeholder.size());
      }
      if (!entry.background_color.empty()) {
        writer.Key("backgroundColor");
        writer.String(entry.background_color.data(), entry.background_color.size());
      }
      if (!entry.color.empty()) {
        writer.Key("color");
        writer.String(entry.color.data(), entry.color.size());
      }
      if (entry.type == ComponentType::kCustom) {
        json::Document props_json;
        auto props = ToJson(Value(entry.custom_props.Get()), props_json.GetAllocator());
        writer.Key("props");
        props.Accept(writer);
      }
      if (entry.type == ComponentType::kSlider || entry.type == ComponentType::kSwitch ||
          entry.type == ComponentType::kDivider || entry.type == ComponentType::kRichText ||
          entry.type == ComponentType::kTabs ||
          (entry.type == ComponentType::kList && entry.virtual_list)) {
        json::Document props_json;
        auto props = ToJson(Value(entry.Props()), props_json.GetAllocator());
        writer.Key("props");
        props.Accept(writer);
      }
      const auto& style = node.layout;
      writer.Key("style");
      writer.StartObject();
      writer.Key("display");
      writer.String(style.display_none ? "none" : "flex");
      writer.Key("opacity");
      writer.Double(entry.opacity);
      writer.Key("position");
      writer.String(style.absolute ? "absolute" : "relative");
      const char* inset_names[] = {"top", "right", "bottom", "left"};
      for (size_t i = 0; i < 4; ++i) {
        optional(inset_names[i], style.inset[i]);
      }
      optional("width", style.width);
      optional("height", style.height);
      optional("minWidth", style.min_width);
      optional("minHeight", style.min_height);
      optional("maxWidth", style.max_width);
      optional("maxHeight", style.max_height);
      optional("aspectRatio", style.aspect_ratio);
      for (const auto& [name, value] : entry.BorderStyles()) {
        json::Document instance;
        auto encoded = ToJson(value, instance.GetAllocator());
        writer.Key(name.c_str());
        encoded.Accept(writer);
      }
      writer.Key("overflow");
      writer.String(entry.overflow.data(), entry.overflow.size());
      writer.Key("flexGrow");
      writer.Double(style.flex_grow);
      writer.Key("flexShrink");
      writer.Double(style.flex_shrink);
      writer.Key("flexDirection");
      writer.String(style.flex_direction == FlexDirection::kRow ? "row" : "column");
      writer.Key("padding");
      writer.Double(style.padding);
      writer.Key("gap");
      writer.Double(style.gap);
      writer.EndObject();
      writer.Key("children");
      writer.StartArray();
      for (const auto& child : node.children) {
        encode(*child);
      }
      writer.EndArray();
      writer.EndObject();
    };
    writer.StartObject();
    writer.Key("revision");
    writer.Uint64(impl_->state.revision());
    writer.Key("root");
    encode(*impl_->elements.root());
    writer.EndObject();
    return {buffer.GetString(), buffer.GetSize()};
  } catch (const Failure& failure) {
    return Error(failure.message);
  } catch (...) {
    return Error("internal tree render failure");
  }
}
#ifndef TEMPLATEX_NO_YOGA
std::string TemplateAssembler::Render(float width, TextMeasureCallback measure, void* context) {
  if (!impl_->synchronous_layout) {
    impl_->synchronous_layout = std::make_unique<RenderCache>();
  }
  return PrepareRender(width)(measure, context, *impl_->synchronous_layout);
}

std::string TemplateAssembler::RenderTyped(float width, TXTypedTextMeasurer measure,
                                           void* context) {
  if (!impl_->synchronous_layout) {
    impl_->synchronous_layout = std::make_unique<RenderCache>();
  }
  return PrepareRender(width, true, measure)(nullptr, context, *impl_->synchronous_layout);
}

TemplateAssembler::RenderTask TemplateAssembler::PrepareRender(float width, bool emit_snapshot) {
  return PrepareRender(width, emit_snapshot, nullptr);
}

TemplateAssembler::RenderTask TemplateAssembler::PrepareRender(float width, bool emit_snapshot,
                                                               TXTypedTextMeasurer typed) {
  if (!impl_->loaded) {
    return [](TextMeasureCallback, void*, RenderCache&) { return Error("no template loaded"); };
  }
  if (!std::isfinite(width) || width < 160 || width > 4096) {
    return [](TextMeasureCallback, void*, RenderCache&) {
      return Error("width must be in [160,4096]");
    };
  }
  auto mutations = TakeMutations();
  auto revision = impl_->state.revision();
  impl_->elements.ClearDirty();
  return
      [mutations = std::move(mutations), revision, width, emit_snapshot, typed, consumed = false](
          TextMeasureCallback measure, void* context, RenderCache& layout) mutable -> std::string {
        if (consumed) {
          return Error("render task already consumed");
        }
        consumed = true;
        try {
          auto status = layout.Apply(mutations);
          if (!status.ok()) {
            return Error(status.message());
          }
          mutations.clear();
          return layout.Render(width, measure, context, revision, emit_snapshot, typed);
        } catch (...) {
          return Error("internal render failure");
        }
      };
}
#endif
}  // namespace templatex
