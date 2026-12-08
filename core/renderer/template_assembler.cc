#include <algorithm>
#include <atomic>

#include "core/renderer/template_assembler_internal.h"
#include "core/value/json_value.h"

namespace templatex {

using namespace assembler_internal;

namespace {
std::atomic<uint64_t> next_instance{0};
}  // namespace

TemplateAssembler::Impl::Impl() : instance(++next_instance) {}
std::string TemplateAssembler::Impl::Install(TemplateAssembler& owner, json::Document& next,
                                             Cache cache, const Value& state,
                                             size_t initial_root_list_count,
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
        const auto& item = *root->list_items[visible].As<Value::Object>();
        covered += *item.at(horizontal ? "estimatedWidth" : "estimatedHeight").AsNumber();
        ++visible;
      }
      // Keep one adjacent cell ready until UIKit supplies the measured viewport.
      initial_root_list_count = std::min(limit, visible + 1);
    }
    owner.SetListWindow(root->id, 0, initial_root_list_count);
  }
  return "{}";
}

Snapshot TemplateAssembler::Impl::BuildTree(const J& def, const Value& state,
                                            const Cache& expressions, bool preserve,
                                            const std::set<size_t>* affected, const RowEdit* edit) {
  Keys(def, {"root", "components"});
  if (!state.Is<Value::Object>() || !JsonField(def, "root")) {
    Fail("template.root and object data required");
  }
  auto composites = JsonField(def, "components");
  if (composites) {
    if (!composites->IsObject() || composites->MemberCount() > 64) {
      Fail("template.components must be object (max 64)");
    }
    for (auto i = composites->MemberBegin(); i != composites->MemberEnd(); ++i) {
      auto name = JsonString(i->name);
      if (!ValidTypeName(name) || name == "Component" || FindComponent(name) ||
          IsCatalogPlatformComponent(name) || custom_components.contains(name)) {
        Fail("invalid composite component name: " + name);
      }
      Keys(i->value, {"props", "root"});
      auto root = JsonField(i->value, "root");
      if (!root || !root->IsObject()) {
        Fail("component root must be object: " + name);
      }
      auto props = JsonField(i->value, "props");
      if (props) {
        if (!props->IsObject() || props->MemberCount() > 64) {
          Fail("component props must be object (max 64)");
        }
        for (auto p = props->MemberBegin(); p != props->MemberEnd(); ++p) {
          auto key = JsonString(p->name);
          if (!ValidTypeName(key) || !p->value.IsString()) {
            Fail("invalid component prop definition");
          }
          auto type = JsonString(p->value);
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
  const std::map<std::string, std::string, std::less<>> empty;
  result.root = Build(def["root"], composites, state, expressions, result,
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

size_t TemplateAssembler::BindingEvaluations() const { return impl_->cache.evaluations; }

MutationBatch TemplateAssembler::TakeMutations() { return impl_->elements.TakeMutations(); }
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
    auto props = JsonField(manifest, "props");
    if (!props || !props->IsObject() || props->MemberCount() > 64) {
      Fail("custom component props must be object (max 64)");
    }
    const bool catalog_component = IsCatalogPlatformComponent(name);
    auto children = JsonField(manifest, "children");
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
      auto key = JsonString(i->name);
      if (key.empty() || key.size() > 64 || !i->value.IsString()) {
        Fail("invalid custom prop definition");
      }
      auto type = JsonString(i->value);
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
    auto def = JsonField(envelope, "template");
    auto data = JsonField(envelope, "data");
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

}  // namespace templatex
