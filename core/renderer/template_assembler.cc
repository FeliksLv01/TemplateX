#include <algorithm>
#include <atomic>

#include "core/renderer/template_assembler_internal.h"

namespace templatex {

using namespace assembler_internal;

namespace {
std::atomic<uint64_t> next_instance{0};
}  // namespace

TemplateAssembler::Impl::Impl() : instance(++next_instance) {}
void TemplateAssembler::Impl::ValidateComponents(const DecodedTemplate& ir) const {
  if (!ir.components) {
    return;
  }
  const auto& components = *ir.components;
  if (components.size() > 64) {
    Fail("template.components must be object (max 64)");
  }
  for (const auto& [name, component] : components) {
    if (!ValidTypeName(name) || name == "Component" || FindComponent(name) ||
        IsCatalogPlatformComponent(name) || custom_components.contains(name)) {
      Fail("invalid composite component name: " + name);
    }
    if (!component.schema_error.empty()) {
      Fail(component.schema_error);
    }
    if (component.props.size() > 64) {
      Fail("component props must be object (max 64)");
    }
    for (const auto& [key, type] : component.props) {
      if (!ValidTypeName(key)) {
        Fail("invalid component prop definition");
      }
      if (type != "string" && type != "number" && type != "boolean" && type != "object" &&
          type != "array") {
        Fail("unsupported component prop type: " + type);
      }
    }
  }
}

std::string TemplateAssembler::Impl::Install(TemplateAssembler& owner, DecodedTemplate ir,
                                             const Value& state, size_t initial_root_list_count) {
  auto next = std::make_unique<DecodedTemplate>(std::move(ir));
  StateStore candidate_state(kMaxDataNodes);
  auto state_status = candidate_state.Replace(state);
  if (!state_status.ok()) {
    Fail(state_status.message());
  }
  auto old_windows = std::move(list_windows);
  list_windows.clear();
  Snapshot snapshot;
  try {
    ValidateComponents(*next);
    snapshot = BuildTree(*next, state, false);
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
  definition = std::move(next);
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
        const auto& item = *root->list_items[visible].As<Value::Object>();
        covered += *item.at(horizontal ? "estimatedWidth" : "estimatedHeight").AsNumber();
        ++visible;
      }
      // Keep one adjacent cell ready until UIKit supplies the measured viewport.
      initial_root_list_count = std::min(limit, visible + 1);
    } else {
      initial_root_list_count = std::min<size_t>(initial_root_list_count, 5);
    }
    owner.SetListWindow(root->id, 0, initial_root_list_count);
  }
  return "{}";
}

Snapshot TemplateAssembler::Impl::BuildTree(const DecodedTemplate& def, const Value& state,
                                            bool preserve, const std::set<size_t>* affected,
                                            const RowEdit* edit) {
  if (!state.Is<Value::Object>()) {
    Fail("template.root and object data required");
  }
  Snapshot result;
  result.edit = edit;
  const std::map<std::string, std::string, std::less<>> empty;
  result.root =
      Build(def.root, def.components ? &*def.components : nullptr, state, def.bindings, result,
            preserve ? current.handles : empty, nullptr, 0, {}, 0, nullptr, {}, affected);
  result.edit = nullptr;
  return result;
}

void TemplateAssembler::Impl::Publish(Snapshot candidate, bool reuse) {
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

TemplateAssembler::TemplateAssembler() : impl_(std::make_unique<Impl>()) {}

TemplateAssembler::~TemplateAssembler() = default;

const Element* TemplateAssembler::FindElement(std::string_view id) const {
  return impl_->elements.Find(id);
}

ElementManager::Statistics TemplateAssembler::NodeStatistics() const {
  return impl_->elements.statistics();
}

size_t TemplateAssembler::BindingEvaluations() const {
  return impl_->definition->bindings.evaluations;
}

MutationBatch TemplateAssembler::TakeMutations() { return impl_->elements.TakeMutations(); }
std::string TemplateAssembler::RegisterComponent(std::string_view input) {
  try {
    if (impl_->loaded) {
      Fail("register components before load");
    }
    auto manifest = ParseInput(input);
    Keys(manifest, {"name", "props", "children", "events"});
    auto field = Field(manifest, "name");
    auto name = std::string(field ? field->AsString().value_or("") : "");
    if (!ValidTypeName(name) || name == "Component") {
      Fail("invalid custom component name");
    }
    if (FindComponent(name) || impl_->custom_components.contains(name)) {
      Fail("component name already registered: " + name);
    }
    auto props_field = Field(manifest, "props");
    auto props = props_field ? props_field->As<Value::Object>() : nullptr;
    if (!props || props->size() > 64) {
      Fail("custom component props must be object (max 64)");
    }
    const bool catalog_component = IsCatalogPlatformComponent(name);
    auto children = Field(manifest, "children");
    if (children && !children->Is<bool>()) {
      Fail("component children must be boolean");
    }
    const bool can_have_children = children && *children->As<bool>();
    if (catalog_component && can_have_children != CatalogPlatformChildren(name)) {
      Fail("catalog component child contract mismatch: " + name);
    }
    if (catalog_component && props->size() != CatalogPlatformPropCount(name)) {
      Fail("catalog component prop signature mismatch: " + name);
    }
    CustomDefinition definition;
    definition.can_have_children = can_have_children;
    definition.catalog_component = catalog_component;
    if (auto events_field = Field(manifest, "events")) {
      auto events_array = events_field->As<Value::Array>();
      if (!events_array || events_array->size() > 32) {
        Fail("custom component events must be array (max 32)");
      }
      for (const auto& entry : *events_array) {
        const auto* event_name = entry.As<std::string>();
        if (!event_name || event_name->empty() || event_name->size() > 64 ||
            !ValidTypeName(*event_name)) {
          Fail("invalid custom event name");
        }
        definition.events.emplace(*event_name);
      }
    }
    for (const auto& [key, value] : *props) {
      if (key.empty() || key.size() > 64 || !value.Is<std::string>()) {
        Fail("invalid custom prop definition");
      }
      const auto& type = *value.As<std::string>();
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
      definition.props.emplace(key, type);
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
    auto [ir, data] = ParseEnvelope(input);
    return impl_->Install(*this, std::move(ir), data, initial_root_list_count);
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
    DecodedTemplate decoded;
    auto status = DecodeTemplate(bytes, &decoded);
    if (!status.ok()) {
      Fail(status.message());
    }
    return impl_->Install(*this, std::move(decoded), ParseInput(data, true), count);
  } catch (const Failure& f) {
    return Error(f.message);
  } catch (...) {
    return Error("internal binary load failure");
  }
}

}  // namespace templatex
