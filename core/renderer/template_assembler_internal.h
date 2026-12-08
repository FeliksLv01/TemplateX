#ifndef TEMPLATEX_CORE_RENDERER_TEMPLATE_ASSEMBLER_INTERNAL_H_
#define TEMPLATEX_CORE_RENDERER_TEMPLATE_ASSEMBLER_INTERNAL_H_

#include <map>
#include <set>
#include <vector>

#include "core/binary/decoded_template.h"
#include "core/binding/dependency_index.h"
#include "core/component/property_catalog.h"
#include "core/renderer/template_assembler.h"
#include "core/state/state_store.h"

namespace templatex::assembler_internal {

namespace json = templatex_rapidjson;
using J = json::Value;

struct ThemeReference {
  std::vector<std::string> keys;
  std::string path;
};

struct Cache {
  std::map<std::string, ThemeReference, std::less<>> theme_references;
  decltype(DecodedTemplate::expressions) expressions;
  mutable size_t evaluations = 0;
};

struct Failure {
  std::string message;
};

struct CustomDefinition {
  std::map<std::string, std::string, std::less<>> props;
  bool can_have_children = false;
  bool catalog_component = false;
};

struct Listener {
  const J* params = nullptr;
  const J* actions = nullptr;
  bool stop = false;
};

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
  std::map<std::string, std::shared_ptr<const ListModel>, std::less<>> lists;
  std::shared_ptr<Element> root;
  std::map<std::string, EventBinding, std::less<>> events;
  std::map<std::string, std::string, std::less<>> handles;
  std::set<std::string, std::less<>> ids;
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

[[noreturn]] void Fail(std::string message);
std::string Pointer(std::string key);
std::string Text(const J& v, const char* key);
std::string Error(const std::string& message);
void Validate(const J& v, size_t& count, size_t depth = 0, size_t limit = 10000);
json::Document Parse(std::string_view input, bool business_data = false);
std::string Source(const J& v);
ThemeReference ThemeReferenceFromPath(const std::vector<std::string>& keys);
void CompileValues(const J& v, Cache& cache);
Value Evaluate(const J& v, const Value& context, const Cache& cache, size_t depth = 0,
               std::vector<std::string>* reads = nullptr);
Value EvaluateProperty(const J& value, const PropertyDefinition* property, const Value& context,
                       const Cache& cache, std::vector<std::string>* reads);
void Keys(const J& v, std::initializer_list<std::string_view> allowed);
bool MatchesType(const Value& value, const std::string& expected);
bool ValidTypeName(const std::string& name);
Listener ReadListener(const J& source, bool gesture, bool target);
void NormalizeReads(std::vector<std::string>& reads);

}  // namespace templatex::assembler_internal

namespace templatex {

struct TemplateAssembler::Impl {
  std::shared_ptr<const std::string> binary_owner;
  templatex_rapidjson::Document definition;
  StateStore state;
  Value theme =
      Value(Value::Object{{"color", Value(Value::Object{})}, {"font", Value(Value::Object{})}});
  assembler_internal::Cache cache;
  assembler_internal::Snapshot current;
  ElementManager elements;
  std::map<std::string, assembler_internal::CustomDefinition, std::less<>> custom_components;
  std::map<std::string, std::pair<size_t, size_t>, std::less<>> list_windows;
#ifndef TEMPLATEX_NO_YOGA
  std::unique_ptr<RenderCache> synchronous_layout;
#endif
  uint64_t instance;
  uint64_t sequence = 0;
  bool loaded = false;

  Impl();
  std::string Install(TemplateAssembler& owner, templatex_rapidjson::Document& next,
                      assembler_internal::Cache cache, const Value& state,
                      size_t initial_root_list_count,
                      std::shared_ptr<const std::string> owner_bytes);
  Value Context(const Value& state, const Value* item, size_t index, const Value* event = nullptr,
                const Value* component_props = nullptr, bool include_data = false);
  Value Resolve(assembler_internal::Binding binding, const Value& context,
                const assembler_internal::Cache& expressions, assembler_internal::Snapshot& out,
                const Value* component_props, const std::set<size_t>* affected,
                const PropertyDefinition* override_property = nullptr);
  static Value ListMetadata(const std::string& list_id, const assembler_internal::ListModel& model,
                            const Value::Object& obj, const std::string& id);
  static const Value::Array& Rows(const assembler_internal::ListModel& model, const Value& state);
  std::shared_ptr<Element> BuildListCell(const std::string& list_id,
                                         const assembler_internal::ListModel& model, size_t i,
                                         const Value& state,
                                         const assembler_internal::Cache& expressions,
                                         assembler_internal::Snapshot& out,
                                         const std::set<size_t>* affected = nullptr);
  std::shared_ptr<Element> Build(
      const assembler_internal::J& def, const assembler_internal::J* composites, const Value& state,
      const assembler_internal::Cache& expressions, assembler_internal::Snapshot& out,
      const std::map<std::string, std::string, std::less<>>& previous, const Value* item = nullptr,
      size_t index = 0, std::string prefix = {}, size_t depth = 0,
      const Value* component_props = nullptr, std::vector<std::string> stack = {},
      const std::set<size_t>* affected = nullptr);
  assembler_internal::Snapshot BuildTree(const assembler_internal::J& def, const Value& state,
                                         const assembler_internal::Cache& expressions,
                                         bool preserve, const std::set<size_t>* affected = nullptr,
                                         const assembler_internal::RowEdit* edit = nullptr);
  void Publish(assembler_internal::Snapshot candidate, bool reuse);
  void RefreshRow(const std::string& field, const std::string& key, size_t position, bool insert,
                  const Value& old);
  void ExecuteActions(const assembler_internal::J& steps, const std::string& key,
                      const Value& event, const assembler_internal::EventBinding& target,
                      Value::Array& actions);
  void EditList(const assembler_internal::J& edit);
  void Patch(const assembler_internal::J& patch);
  void PatchValues(const Value& values);
  void RefreshBindings(Value next, const std::set<std::string, std::less<>>& changed);
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_RENDERER_TEMPLATE_ASSEMBLER_INTERNAL_H_
