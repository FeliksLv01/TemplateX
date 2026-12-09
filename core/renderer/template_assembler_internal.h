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

namespace templatex {
enum class SchemaType : uint8_t { kString, kNumber, kBoolean, kObject, kArray };
template <>
struct EnumNames<SchemaType> {
  static constexpr std::array<std::string_view, 5> kNames = {"string", "number", "boolean",
                                                             "object", "array"};
};
enum class BuiltinAction : uint8_t { kSetState, kEditList };
template <>
struct EnumNames<BuiltinAction> {
  static constexpr std::array<std::string_view, 2> kNames = {"setState", "editList"};
};
}  // namespace templatex

namespace templatex::assembler_internal {
inline constexpr char kCompositeType[] = "Component";
inline constexpr char kDataRoot[] = "data";

template <class Map>
const typename Map::mapped_type* Find(const Map& map, std::string_view key) {
  auto it = map.find(key);
  return it == map.end() ? nullptr : &it->second;
}

template <class T>
const T* Find(const std::vector<std::pair<std::string, T>>& entries, std::string_view key) {
  for (const auto& [name, value] : entries) {
    if (name == key) {
      return &value;
    }
  }
  return nullptr;
}

struct Failure {
  std::string message;
};

struct CustomDefinition {
  std::map<std::string, std::string, std::less<>> props;
  std::set<std::string, std::less<>> events;
  bool can_have_children = false;
  bool catalog_component = false;
};

struct EventBinding {
  std::string name;
  std::optional<EventName> builtin_name;
  std::string target_id;
  const IRListener* listener;
  const IRListener* capture;
  Value item;
  size_t index;
  bool has_item;
  Value component_props;
};

struct Binding {
  std::string id;
  const PropertyDefinition* property;
  const IRValue* source;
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
  const IRNode::Cells* cells = nullptr;
  const IRComponents* composites = nullptr;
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
  std::map<std::pair<std::string, const IRValue*>, size_t> binding_lookup;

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
Value ParseInput(std::string_view input, bool business_data = false);
std::pair<DecodedTemplate, Value> ParseEnvelope(std::string_view input);
std::string EncodeOutput(const Value& value);
void Keys(const Value& value, std::initializer_list<std::string_view> allowed);
inline const Value* Field(const Value& value, std::string_view name) {
  auto fields = value.As<Value::Object>();
  return fields ? Find(*fields, name) : nullptr;
}

std::string Error(const std::string& message);
Value Evaluate(const IRValue& v, const Value& context, const ExpressionTable& cache,
               size_t depth = 0, std::vector<std::string>* reads = nullptr);
Value EvaluateProperty(const IRValue& value, const PropertyDefinition* property,
                       const Value& context, const ExpressionTable& cache,
                       std::vector<std::string>* reads);
bool MatchesType(const Value& value, const std::string& expected);
bool ValidTypeName(const std::string& name);
void NormalizeReads(std::vector<std::string>& reads);

}  // namespace templatex::assembler_internal

namespace templatex {

struct TemplateAssembler::Impl {
  std::unique_ptr<const DecodedTemplate> definition = std::make_unique<DecodedTemplate>();
  StateStore state;
  Value theme =
      Value(Value::Object{{"color", Value(Value::Object{})}, {"font", Value(Value::Object{})}});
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
  void ValidateComponents(const DecodedTemplate& ir) const;
  std::string Install(TemplateAssembler& owner, DecodedTemplate next, const Value& state,
                      size_t initial_root_list_count);
  Value Context(const Value& state, const Value* item, size_t index, const Value* event = nullptr,
                const Value* component_props = nullptr, bool include_data = false);
  Value Resolve(assembler_internal::Binding binding, const Value& context,
                const ExpressionTable& expressions, assembler_internal::Snapshot& out,
                const Value* component_props, const std::set<size_t>* affected,
                const PropertyDefinition* override_property = nullptr);
  static Value ListMetadata(const std::string& list_id, const assembler_internal::ListModel& model,
                            const Value::Object& obj, const std::string& id);
  static const Value::Array& Rows(const assembler_internal::ListModel& model, const Value& state);
  std::shared_ptr<Element> BuildListCell(const std::string& list_id,
                                         const assembler_internal::ListModel& model, size_t i,
                                         const Value& state, const ExpressionTable& expressions,
                                         assembler_internal::Snapshot& out,
                                         const std::set<size_t>* affected = nullptr);
  std::shared_ptr<Element> Build(const IRNode& def, const IRComponents* composites,
                                 const Value& state, const ExpressionTable& expressions,
                                 assembler_internal::Snapshot& out,
                                 const std::map<std::string, std::string, std::less<>>& previous,
                                 const Value* item = nullptr, size_t index = 0,
                                 std::string prefix = {}, size_t depth = 0,
                                 const Value* component_props = nullptr,
                                 std::vector<std::string> stack = {},
                                 const std::set<size_t>* affected = nullptr);
  assembler_internal::Snapshot BuildTree(const DecodedTemplate& def, const Value& state,
                                         bool preserve, const std::set<size_t>* affected = nullptr,
                                         const assembler_internal::RowEdit* edit = nullptr);
  void Publish(assembler_internal::Snapshot candidate, bool reuse);
  void RefreshRow(const std::string& field, const std::string& key, size_t position, bool insert,
                  const Value& old);
  void ExecuteActions(const std::vector<IRAction>& steps, const std::string& key,
                      const Value& event, const assembler_internal::EventBinding& target,
                      Value::Array& actions);
  void EditList(const Value& edit);
  void PatchValues(const Value& values);
  void RefreshBindings(Value next, const std::set<std::string, std::less<>>& changed);
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_RENDERER_TEMPLATE_ASSEMBLER_INTERNAL_H_
