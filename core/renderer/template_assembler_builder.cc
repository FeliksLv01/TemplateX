#include <algorithm>

#include "core/renderer/template_assembler_internal.h"

namespace templatex {

using namespace assembler_internal;

std::shared_ptr<Element> TemplateAssembler::Impl::Build(
    const IRNode& def, const IRComponents* composites, const Value& state,
    const ExpressionTable& expressions, Snapshot& out,
    const std::map<std::string, std::string, std::less<>>& previous, const Value* item,
    size_t index, std::string prefix, size_t depth, const Value* component_props,
    std::vector<std::string> stack, const std::set<size_t>* affected) {
  if (depth > 32 || out.ids.size() >= 1000) {
    Fail("template node budget exceeded");
  }

  if (!def.error.empty()) {
    Fail(def.error);
  }
  const auto& type_name = def.type_name;
  if (type_name == kCompositeType &&
      (def.children || def.cells || def.template_node || !def.events.empty())) {
    Fail("unsupported component field");
  }
  if (type_name != kCompositeType && def.component) {
    Fail("unsupported field: component");
  }
  const auto& local = def.id;
  if (local.empty() || local.find('/') != std::string::npos) {
    Fail("node id must be nonempty and contain no slash");
  }

  if (type_name == kCompositeType) {
    auto name = def.component.value_or("");
    if (!composites || name.empty()) {
      Fail("component reference requires template.components");
    }
    auto definition = Find(*composites, name);
    if (!definition) {
      Fail("unknown composite component: " + name);
    }
    if (std::find(stack.begin(), stack.end(), name) != stack.end()) {
      Fail("recursive composite component: " + name);
    }
    stack.push_back(name);
    Value::Object values;
    const auto parent_context = Context(state, item, index, nullptr, component_props);
    for (const auto& [key, expected] : definition->props) {
      auto source = Find(def.props, key);
      if (!source) {
        Fail("missing component prop: " + name + "." + key);
      }
      auto value =
          Resolve({prefix + local, nullptr, source, item ? *item : Value(), index, item != nullptr},
                  parent_context, expressions, out, component_props, affected);
      // Component inputs trigger a candidate subtree only when their actual
      // data dependencies change; unrelated state never reevaluates it.
      if (!MatchesType(value, expected)) {
        Fail("component prop " + name + "." + key + " must be " + expected);
      }
      values.emplace(std::move(key), std::move(value));
    }
    for (const auto& [key, source] : def.props) {
      if (!Find(definition->props, key)) {
        Fail("unknown component prop: " + name + "." + key);
      }
    }

    Value scope(std::move(values));
    auto node = Build(definition->root, composites, state, expressions, out, previous, item, index,
                      prefix + local + "/", depth + 1, &scope, std::move(stack), affected);
    for (const auto& [key, source] : def.style) {
      auto property = FindProperty(node->type, PropertyDomain::kStyle, key);
      if (!property) {
        Fail("component root style." + key + " is unsupported");
      }
      auto value = Resolve(
          {prefix + local, nullptr, &source, item ? *item : Value(), index, item != nullptr},
          parent_context, expressions, out, component_props, affected, property);
      std::string error;
      if (!ValidateProperty(*property, value, &error)) {
        Fail("component root style." + key + " " + error);
      }
      auto status = node->ApplyProperty(PropertyDomain::kStyle, key, value);
      if (!status.ok()) {
        Fail("component root style." + key + " " + status.message());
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
  if (def.template_node && !CatalogSupportsNodeField(type_name, "template")) {
    Fail("template is only supported on List");
  }
  if (def.cells && !CatalogSupportsNodeField(type_name, "cells")) {
    Fail("cells is only supported on List");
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

  const auto& props = def.props;
  Value items_value;
  bool has_items = false;
  for (const auto& [name, source] : props) {
    if (is_custom) {
      auto definition = custom->second.props.find(name);
      if (definition == custom->second.props.end()) {
        Fail(node.id + ".props." + name + " is unsupported");
      }
      const auto& expected = definition->second;
      auto value = Resolve({node.id, nullptr, &source, item ? *item : Value(), index,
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
        Resolve({node.id, property, &source, item ? *item : Value(), index, item != nullptr},
                context, expressions, out, component_props, affected);
    if (property->id == PropertyId::kItems) {
      std::string error;
      if (!ValidateProperty(*property, value, &error)) {
        Fail(node.id + ".props." + name + " " + error);
      }
      items_value = std::move(value);
      has_items = true;
    } else {
      auto status = entry.ApplyProperty(PropertyDomain::kProps, name, value);
      if (!status.ok()) {
        Fail(node.id + ".props." + name + " " +
             (property->id == PropertyId::kOrientation
                  ? (value.Is<std::string>() ? "must be vertical or horizontal" : "must be string")
                  : status.message()));
      }
    }
  }
  if (node.type == ComponentType::kRichText && !Find(props, "spans")) {
    Fail(node.id + ".props.spans is required");
  }
  if ((text || button) && !Find(props, "text")) {
    Fail(node.id + ".props.text is required");
  }
  if (image && (!Find(props, "url") && !Find(props, "src"))) {
    Fail(node.id + ".props.url or src is required");
  }
  if (image &&
      ((Find(props, "url") && Find(props, "src")) || (Find(props, "fit") && Find(props, "mode")))) {
    Fail(node.id + ".props has duplicate image aliases");
  }
  node.layout.flex_shrink = 0;
  node.layout.flex_direction =
      node.type == ComponentType::kRow || ((list || node.type == ComponentType::kScroll) &&
                                           entry.orientation == Orientation::kHorizontal)
          ? FlexDirection::kRow
          : FlexDirection::kColumn;
  if (node.type == ComponentType::kDivider) {
    if (Find(props, "orientation") && Find(props, "axis")) {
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

  for (const auto& [name, source] : def.style) {
    auto property = FindProperty(node.type, PropertyDomain::kStyle, name);
    if (!property) {
      Fail(node.id + ".style." + name + " is unsupported");
    }
    auto value =
        Resolve({node.id, property, &source, item ? *item : Value(), index, item != nullptr},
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
  for (const auto& [name, handlers] : def.events) {
    const auto event_name = ParseEnum<EventName>(name);
    bool gesture = IsGestureEvent(event_name);
    bool custom_event = is_custom && custom->second.events.contains(name);
    if (!FindEvent(node.type, name) && !(gesture && is_custom) && !custom_event) {
      Fail(node.id + ".events." + name + " is unsupported");
    }
    if (!handlers.error.empty()) {
      Fail(handlers.error);
    }
    const auto key = event_name == EventName::kPress ? node.id : node.id + "/" + name + "/";
    auto old = previous.find(key);
    auto handle = old == previous.end()
                      ? std::to_string(instance) + ":" + std::to_string(++sequence)
                      : old->second;
    if (event_name == EventName::kPress) {
      entry.action = handle;
    } else if (event_name == EventName::kLongPress) {
      entry.long_press_action = handle;
    } else if (!is_custom) {
      if (event_name == EventName::kChange) {
        entry.change_action = handle;
      } else if (event_name == EventName::kChangeEnd) {
        entry.MutableControls().change_end_action = handle;
      } else if (event_name == EventName::kInput) {
        entry.input_action = handle;
      } else if (event_name == EventName::kLoad) {
        entry.load_action = handle;
      } else {
        entry.error_action = handle;
      }
    }
    out.handles.emplace(key, handle);
    EventBinding event{name,
                       event_name,
                       node.id,
                       &handlers.target,
                       handlers.capture ? &*handlers.capture : nullptr,
                       item ? *item : Value(),
                       index,
                       item != nullptr,
                       component_props ? *component_props : Value()};
    out.events.emplace(handle, std::move(event));
  }

  if (list) {
    auto model = def.template_node.get();
    auto cells = def.cells ? &*def.cells : nullptr;
    node.virtual_list = cells != nullptr;
    if (!has_items || (model == nullptr) == (cells == nullptr) || def.children) {
      Fail("List requires props.items and exactly one of template or cells, no children");
    }
    if (cells && (cells->empty() || cells->size() > 64)) {
      Fail("List cells must be a nonempty object (max 64)");
    }
    auto array = items_value.As<Value::Array>();
    if (!array || (model && array->size() > 100) || array->size() > 10000) {
      Fail("List items must evaluate to array (max 100 legacy, 10000 virtual)");
    }
    std::shared_ptr<ListModel> list_model;
    if (cells) {
      list_model = std::make_shared<ListModel>();
      list_model->cells = cells;
      list_model->composites = composites;
      auto ref = Find(props, "items")->expression();
      if (!component_props && ref) {
        const auto& path = expressions.expressions.at(ref->index)->StaticMemberPath();
        if (path.size() == 2 && path.front() == kDataRoot) {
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
        auto metadata =
            ListMetadata(node.id, *list_model, *(*array)[i].As<Value::Object>(), out.edit->key);
        if (out.edit->insert) {
          auto& items = node.list_items.Write();
          items.insert(items.begin() + i, std::move(metadata));
        } else if (node.list_items[i] != metadata) {
          node.list_items.Write()[i] = std::move(metadata);
        }
      }
    } else {
      std::set<std::string_view> keys;
      for (size_t i = 0; i < array->size(); ++i) {
        auto& row = (*array)[i];
        auto obj = row.As<Value::Object>();
        if (!obj) {
          Fail("list item must be object");
        }
        auto key = obj->find(cells ? "key" : "id");
        auto id = key == obj->end() ? nullptr : key->second.As<std::string>();
        if (!id || id->empty() || id->find('/') != std::string::npos) {
          Fail("item key must be nonempty string without slash");
        }
        if (!keys.insert(*id).second) {
          Fail("duplicate list item key: " + *id);
        }
        auto prefix = node.id + "/" + *id + "/";
        if (model) {
          node.children.push_back(Build(*model, composites, state, expressions, out, previous, &row,
                                        i, prefix, depth + 1, component_props, stack, affected));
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
    if (def.children) {
      if (!(component ? component->can_have_children : custom->second.can_have_children)) {
        Fail("invalid children");
      }
      for (auto& child : *def.children) {
        node.children.push_back(Build(child, composites, state, expressions, out, previous, item,
                                      index, prefix, depth + 1, component_props, stack, affected));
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

}  // namespace templatex
