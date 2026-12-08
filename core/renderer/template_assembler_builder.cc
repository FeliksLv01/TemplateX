#include <algorithm>

#include "core/renderer/template_assembler_internal.h"
#include "core/value/json_value.h"

namespace templatex {

using namespace assembler_internal;

std::shared_ptr<Element> TemplateAssembler::Impl::Build(
    const J& def, const J* composites, const Value& state, const Cache& expressions, Snapshot& out,
    const std::map<std::string, std::string, std::less<>>& previous, const Value* item,
    size_t index, std::string prefix, size_t depth, const Value* component_props,
    std::vector<std::string> stack, const std::set<size_t>* affected) {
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
    auto definition = JsonField(*composites, name.c_str());
    if (!definition) {
      Fail("unknown composite component: " + name);
    }
    if (std::find(stack.begin(), stack.end(), name) != stack.end()) {
      Fail("recursive composite component: " + name);
    }
    stack.push_back(name);
    auto parameters = JsonField(*definition, "props");
    auto supplied = JsonField(def, "props");
    if (supplied && !supplied->IsObject()) {
      Fail("component props must be object");
    }
    Value::Object values;
    const auto parent_context = Context(state, item, index, nullptr, component_props);
    if (parameters) {
      for (auto i = parameters->MemberBegin(); i != parameters->MemberEnd(); ++i) {
        auto key = JsonString(i->name);
        auto source = supplied ? JsonField(*supplied, key.c_str()) : nullptr;
        if (!source) {
          Fail("missing component prop: " + name + "." + key);
        }
        auto value = Resolve(
            {prefix + local, nullptr, source, item ? *item : Value(), index, item != nullptr},
            parent_context, expressions, out, component_props, affected);
        // Component inputs trigger a candidate subtree only when their actual
        // data dependencies change; unrelated state never reevaluates it.
        auto expected = JsonString(i->value);
        if (!MatchesType(value, expected)) {
          Fail("component prop " + name + "." + key + " must be " + expected);
        }
        values.emplace(std::move(key), std::move(value));
      }
    }
    if (supplied) {
      for (auto i = supplied->MemberBegin(); i != supplied->MemberEnd(); ++i) {
        if (!parameters || !parameters->HasMember(i->name)) {
          Fail("unknown component prop: " + name + "." + JsonString(i->name));
        }
      }
    }

    Value scope(std::move(values));
    auto node =
        Build(*JsonField(*definition, "root"), composites, state, expressions, out, previous, item,
              index, prefix + local + "/", depth + 1, &scope, std::move(stack), affected);
    if (auto style = JsonField(def, "style")) {
      if (!style->IsObject()) {
        Fail("component style must be object");
      }
      auto* entry = node.get();
      for (auto i = style->MemberBegin(); i != style->MemberEnd(); ++i) {
        auto key = JsonString(i->name);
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
    if (JsonField(def, field) && !CatalogSupportsNodeField(type_name, field)) {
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

  auto props = JsonField(def, "props");
  Value items_value;
  bool has_items = false;
  if (props) {
    if (!props->IsObject()) {
      Fail(node.id + ".props must be object");
    }
    for (auto i = props->MemberBegin(); i != props->MemberEnd(); ++i) {
      auto name = JsonString(i->name);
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
          Fail(
              node.id + ".props." + name + " " +
              (property->id == PropertyId::kOrientation
                   ? (value.Is<std::string>() ? "must be vertical or horizontal" : "must be string")
                   : status.message()));
        }
      }
    }
  }
  if (node.type == ComponentType::kRichText && (!props || !JsonField(*props, "spans"))) {
    Fail(node.id + ".props.spans is required");
  }
  if ((text || button) && (!props || !JsonField(*props, "text"))) {
    Fail(node.id + ".props.text is required");
  }
  if (image && (!props || (!JsonField(*props, "url") && !JsonField(*props, "src")))) {
    Fail(node.id + ".props.url or src is required");
  }
  if (image && props &&
      ((JsonField(*props, "url") && JsonField(*props, "src")) ||
       (JsonField(*props, "fit") && JsonField(*props, "mode")))) {
    Fail(node.id + ".props has duplicate image aliases");
  }
  node.layout.flex_shrink = 0;
  node.layout.flex_direction =
      node.type == ComponentType::kRow || ((list || node.type == ComponentType::kScroll) &&
                                           entry.list_orientation == "horizontal")
          ? FlexDirection::kRow
          : FlexDirection::kColumn;
  if (node.type == ComponentType::kDivider) {
    if (props && JsonField(*props, "orientation") && JsonField(*props, "axis")) {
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

  if (auto style = JsonField(def, "style")) {
    if (!style->IsObject()) {
      Fail(node.id + ".style must be object");
    }
    for (auto i = style->MemberBegin(); i != style->MemberEnd(); ++i) {
      auto name = JsonString(i->name);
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

  if (auto events = JsonField(def, "events")) {
    Keys(*events, {"press", "longPress", "load", "error", "input", "change", "changeEnd"});
    for (const auto& member : events->GetObject()) {
      auto name = JsonString(member.name);
      bool gesture = IsGestureEvent(name);
      if (!FindEvent(node.type, name) &&
          !(gesture && is_custom && custom->second.catalog_component)) {
        Fail(node.id + ".events." + name + " is unsupported");
      }
      auto listener = ReadListener(member.value, gesture, true);
      auto capture = JsonField(member.value, "capture");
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
    auto model = JsonField(def, "template");
    auto cells = JsonField(def, "cells");
    node.virtual_list = cells != nullptr;
    if (!has_items || (model == nullptr) == (cells == nullptr) || JsonField(def, "children")) {
      Fail("List requires props.items and exactly one of template or cells, no children");
    }
    if (cells && (!cells->IsObject() || cells->MemberCount() == 0 || cells->MemberCount() > 64)) {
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
      const auto it = expressions.expressions.find(Source(*JsonField(*props, "items")));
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
    if (JsonField(def, "template")) {
      Fail("template is only supported on List");
    }
    if (JsonField(def, "cells")) {
      Fail("cells is only supported on List");
    }
    if (auto children = JsonField(def, "children")) {
      if (!children->IsArray() ||
          !(component ? component->can_have_children : custom->second.can_have_children)) {
        Fail("invalid children");
      }
      for (auto& child : children->GetArray()) {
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
