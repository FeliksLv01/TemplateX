#include "core/a2ui/demo_surface.h"

#include <cmath>
#include <initializer_list>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

#include <rapidjson/document.h>
#include <rapidjson/pointer.h>

#include "core/base/parse_utils.h"
#include "core/value/json_value.h"

namespace templatex {
namespace {
namespace json = templatex_rapidjson;
using J = json::Value;
using Allocator = json::Document::AllocatorType;
constexpr std::string_view kStyledCatalog = "urn:templatex:a2ui:catalog:styled:v1";
constexpr std::string_view kCatalog =
    "https://a2ui.org/specification/v0_9_1/catalogs/basic/catalog.json";

std::string RequiredString(const J& value, const char* name) {
  auto field = JsonField(value, name);
  if (!field || !field->IsString() || field->GetStringLength() == 0) {
    throw std::runtime_error(std::string("missing or invalid ") + name);
  }
  return JsonString(*field);
}

J Copy(const J& value, Allocator& alloc) {
  J result;
  result.CopyFrom(value, alloc);
  return result;
}

void AddString(J& object, const char* key, std::string_view value, Allocator& alloc) {
  object.AddMember(J(key, alloc), J(value.data(), static_cast<json::SizeType>(value.size()), alloc),
                   alloc);
}

bool ValidId(const std::string& id) {
  return !id.empty() && id.size() <= 128 && id.find('/') == std::string::npos &&
         !id.starts_with("__a2ui_");
}

void CheckKeys(const J& value, std::initializer_list<std::string_view> allowed) {
  if (!value.IsObject()) {
    throw std::runtime_error("expected object");
  }
  for (auto member = value.MemberBegin(); member != value.MemberEnd(); ++member) {
    const auto name = JsonString(member->name);
    bool found = false;
    for (auto key : allowed) {
      found |= key == name;
    }
    if (!found) {
      throw std::runtime_error("unsupported field: " + name);
    }
  }
}

void ValidateJson(const J& value, size_t& count, unsigned depth = 0) {
  if (++count > 20000 || depth > 48) {
    throw std::runtime_error("A2UI JSON budget exceeded");
  }
  if (value.IsNumber() && !std::isfinite(value.GetDouble())) {
    throw std::runtime_error("non-finite number");
  }
  if (value.IsObject()) {
    std::set<std::string_view> keys;
    for (auto member = value.MemberBegin(); member != value.MemberEnd(); ++member) {
      if (!keys.insert(JsonStringView(member->name)).second) {
        throw std::runtime_error("duplicate JSON key");
      }
      ValidateJson(member->value, count, depth + 1);
    }
  }
  if (value.IsArray()) {
    for (const auto& child : value.GetArray()) {
      ValidateJson(child, count, depth + 1);
    }
  }
}

void ValidateDynamicString(const J& value) {
  if (value.IsString()) {
    return;
  }
  CheckKeys(value, {"path"});
  RequiredString(value, "path");
}

void ValidateComponent(const J& value, bool styled = false) {
  if (JsonField(value, "backgroundColor") || JsonField(value, "color")) {
    if (!styled) {
      throw std::runtime_error("color fields require TemplateX Styled Catalog");
    }
    for (auto name : {"backgroundColor", "color"}) {
      if (auto color = JsonField(value, name)) {
        if (std::string_view(name) == "color" && RequiredString(value, "component") != "Text") {
          throw std::runtime_error("color is supported on Text only");
        }
        if (!color->IsString()) {
          throw std::runtime_error("color must be a hex string");
        }
        if (!IsValidHexColor(JsonStringView(*color))) {
          throw std::runtime_error("color must be #RRGGBB or #RRGGBBAA");
        }
      }
    }
    json::Document base;
    base.CopyFrom(value, base.GetAllocator());
    base.RemoveMember("backgroundColor");
    base.RemoveMember("color");
    ValidateComponent(base);
    return;
  }
  const auto id = RequiredString(value, "id");
  if (!ValidId(id)) {
    throw std::runtime_error("invalid component ID");
  }
  const auto type = RequiredString(value, "component");
  if (type == "Column" || type == "Row" || type == "List") {
    CheckKeys(value, {"id", "component", "children", "direction", "weight", "justify", "align"});
    auto children = JsonField(value, "children");
    if (!children) {
      throw std::runtime_error(type + " requires children");
    }
    if (children->IsArray()) {
      for (const auto& child : children->GetArray()) {
        if (!child.IsString() || child.GetStringLength() == 0) {
          throw std::runtime_error("children must contain nonempty IDs");
        }
      }
    } else {
      CheckKeys(*children, {"path", "componentId"});
      RequiredString(*children, "path");
      RequiredString(*children, "componentId");
    }
    if (auto direction = JsonField(value, "direction")) {
      if (type != "List" || !direction->IsString() ||
          (JsonString(*direction) != "vertical" && JsonString(*direction) != "horizontal")) {
        throw std::runtime_error("invalid List direction");
      }
    }
  } else if (type == "Card") {
    CheckKeys(value, {"id", "component", "child", "weight"});
    RequiredString(value, "child");
  } else if (type == "Text") {
    CheckKeys(value, {"id", "component", "text", "variant", "weight"});
    auto text = JsonField(value, "text");
    if (!text) {
      throw std::runtime_error("Text requires text");
    }
    ValidateDynamicString(*text);
  } else if (type == "Image") {
    CheckKeys(value, {"id", "component", "url", "description", "fit", "variant", "weight"});
    auto url = JsonField(value, "url");
    if (!url) {
      throw std::runtime_error("Image requires url");
    }
    ValidateDynamicString(*url);
    if (auto description = JsonField(value, "description")) {
      ValidateDynamicString(*description);
    }
  } else if (type == "Button") {
    CheckKeys(value, {"id", "component", "child", "action", "variant", "weight"});
    RequiredString(value, "child");
    auto action = JsonField(value, "action");
    if (!action) {
      throw std::runtime_error("Button requires action");
    }
    CheckKeys(*action, {"event"});
    auto event = JsonField(*action, "event");
    if (!event) {
      throw std::runtime_error("demo supports event actions only");
    }
    CheckKeys(*event, {"name", "context"});
    RequiredString(*event, "name");
    if (auto context = JsonField(*event, "context"); context && !context->IsObject()) {
      throw std::runtime_error("event context must be object");
    }
  } else {
    throw std::runtime_error("unsupported A2UI demo component: " + type);
  }
  if (auto weight = JsonField(value, "weight")) {
    if (!weight->IsNumber() || weight->GetDouble() < 0 || weight->GetDouble() > 1000) {
      throw std::runtime_error("weight must be number in [0,1000]");
    }
  }
  for (auto name : {"variant", "justify", "align"}) {
    if (auto field = JsonField(value, name)) {
      if (!field->IsString()) {
        throw std::runtime_error(std::string(name) + " must be string");
      }
    }
  }
}

const J* Resolve(const J& data, const J& binding, const J* scope = nullptr) {
  if (!binding.IsObject()) {
    return &binding;
  }
  auto path = JsonField(binding, "path");
  if (!path || !path->IsString()) {
    throw std::runtime_error("dynamic value requires path");
  }
  auto name = JsonString(*path);
  if (name.empty()) {
    throw std::runtime_error("empty data path");
  }
  if (name == "/") {
    return &data;
  }
  if (name == ".") {
    return scope;
  }
  const J* base = &data;
  if (name.front() != '/') {
    base = scope;
    name.insert(name.begin(), '/');
  }
  if (!base) {
    return nullptr;
  }
  json::Pointer pointer(name.c_str());
  if (!pointer.IsValid()) {
    throw std::runtime_error("invalid data path");
  }
  return pointer.Get(*base);
}

std::string BindingPath(const J& binding, const std::string& scope_path) {
  auto name = RequiredString(binding, "path");
  if (name == "/") {
    return {};
  }
  if (name == ".") {
    return scope_path;
  }
  return name.front() == '/' ? name : scope_path + "/" + name;
}

const J* ScopeAt(const J& data, const std::string& path) {
  if (path.empty()) {
    return &data;
  }
  json::Pointer pointer(path.c_str());
  return pointer.IsValid() ? pointer.Get(data) : nullptr;
}

std::string Text(const J& data, const J& binding, const J* scope = nullptr) {
  const J* value = Resolve(data, binding, scope);
  if (!value || value->IsNull()) {
    return {};
  }
  if (value->IsString()) {
    return JsonString(*value);
  }
  if (value->IsBool()) {
    return value->GetBool() ? "true" : "false";
  }
  if (value->IsNumber()) {
    return EncodeJson(*value);
  }
  return EncodeJson(*value);
}

std::string SafeTemplateLiteral(std::string value) {
  // TemplateX treats whole-string ${...} as an expression; A2UI text is data.
  if (value.starts_with("${")) {
    value.insert(value.begin(), '$');
  }
  return value;
}

std::string UnescapePointerSegment(std::string_view input) {
  std::string result;
  for (size_t i = 0; i < input.size(); ++i) {
    if (input[i] != '~') {
      result += input[i];
      continue;
    }
    if (++i == input.size() || (input[i] != '0' && input[i] != '1')) {
      throw std::runtime_error("invalid JSON Pointer escape");
    }
    result += input[i] == '0' ? '~' : '/';
  }
  return result;
}

std::string ExpressionFor(const J& binding, const std::string& scope_path,
                          std::string_view fallback) {
  const auto path = BindingPath(binding, scope_path);
  if (path.empty()) {
    throw std::runtime_error("root object cannot be bound as string");
  }
  std::string expression = "data";
  for (size_t start = 1; start <= path.size();) {
    const auto end = path.find('/', start);
    auto segment = UnescapePointerSegment(
        std::string_view(path).substr(start, end == std::string::npos ? end : end - start));
    if (!segment.empty() && segment.find_first_not_of("0123456789") == std::string::npos &&
        (segment == "0" || segment.front() != '0')) {
      expression += "[" + segment + "]";
    } else {
      json::Document scratch;
      J quoted(segment.c_str(), static_cast<json::SizeType>(segment.size()),
               scratch.GetAllocator());
      expression += "[" + EncodeJson(quoted) + "]";
    }
    if (end == std::string::npos) {
      break;
    }
    start = end + 1;
  }
  json::Document scratch;
  J default_value(fallback.data(), static_cast<json::SizeType>(fallback.size()),
                  scratch.GetAllocator());
  return "${" + expression + " ?? " + EncodeJson(default_value) + "}";
}

std::string BoundText(const J& data, const J& binding, const J* scope,
                      const std::string& scope_path, std::string_view fallback) {
  if (!binding.IsObject()) {
    return SafeTemplateLiteral(Text(data, binding, scope));
  }
  auto resolved = Resolve(data, binding, scope);
  if (!resolved || resolved->IsString() || resolved->IsNull()) {
    return ExpressionFor(binding, scope_path, fallback);
  }
  return SafeTemplateLiteral(Text(data, binding, scope));
}

J ResolveContext(const J& data, const J& value, const J* scope, Allocator& alloc) {
  if (value.IsObject() && JsonField(value, "path")) {
    auto resolved = Resolve(data, value, scope);
    return resolved ? Copy(*resolved, alloc) : J();
  }
  if (value.IsObject()) {
    J result(json::kObjectType);
    for (auto item = value.MemberBegin(); item != value.MemberEnd(); ++item) {
      result.AddMember(Copy(item->name, alloc), ResolveContext(data, item->value, scope, alloc),
                       alloc);
    }
    return result;
  }
  if (value.IsArray()) {
    J result(json::kArrayType);
    for (const auto& item : value.GetArray()) {
      result.PushBack(ResolveContext(data, item, scope, alloc), alloc);
    }
    return result;
  }
  return Copy(value, alloc);
}

bool BindingsReady(const J& data, const J& value, const J* scope) {
  if (value.IsObject() && JsonField(value, "path")) {
    return Resolve(data, value, scope) != nullptr;
  }
  if (value.IsObject()) {
    for (auto member = value.MemberBegin(); member != value.MemberEnd(); ++member) {
      if (!BindingsReady(data, member->value, scope)) {
        return false;
      }
    }
  }
  if (value.IsArray()) {
    for (const auto& child : value.GetArray()) {
      if (!BindingsReady(data, child, scope)) {
        return false;
      }
    }
  }
  return true;
}
}  // namespace

struct A2UIDemoSurface::Impl {
  struct ActionSource {
    std::string component_id;
    std::string scope_path;
  };

  std::string surface_id;
  std::string catalog_id;
  std::map<std::string, std::string, std::less<>> components;
  std::map<std::string, ActionSource, std::less<>> actions;
  json::Document data;

  Impl() { data.SetObject(); }

  json::Document Component(const std::string& id) const {
    auto found = components.find(id);
    if (found == components.end()) {
      throw std::runtime_error("missing component: " + id);
    }
    json::Document result;
    result.Parse(found->second.c_str());
    if (result.HasParseError()) {
      throw std::runtime_error("invalid stored component");
    }
    return result;
  }

  bool DirectChildAvailable(const std::string& id,
                            std::set<std::string, std::less<>>& missing) const {
    if (!components.contains(id)) {
      missing.insert(id);
      return false;
    }
    auto source = Component(id);
    auto type = RequiredString(source, "component");
    if (type == "Button" || type == "Card") {
      auto child = RequiredString(source, "child");
      if (!components.contains(child)) {
        missing.insert(child);
        return false;
      }
    }
    return true;
  }

  J Build(const std::string& id, Allocator& alloc, std::set<std::string, std::less<>>& rendered,
          std::set<std::string, std::less<>> stack, std::set<std::string, std::less<>>& missing,
          std::map<std::string, ActionSource, std::less<>>& new_actions, unsigned depth,
          const J* scope = nullptr, const std::string& scope_path = {},
          const std::string& prefix = {}) const {
    if (depth > 32 || rendered.size() >= 1000) {
      throw std::runtime_error("component budget exceeded");
    }
    if (!stack.insert(id).second) {
      throw std::runtime_error("cyclic component reference: " + id);
    }
    const auto render_id = prefix + id;
    if (!rendered.insert(render_id).second) {
      throw std::runtime_error("duplicate rendered component: " + render_id);
    }
    auto source = Component(id);
    auto type = RequiredString(source, "component");
    J node(json::kObjectType);
    AddString(node, "id", render_id, alloc);
    J props(json::kObjectType);
    J style(json::kObjectType);
    J children(json::kArrayType);
    // The Basic Catalog has no overflow property. Its presentation containers
    // must preserve nested Card shadows instead of inheriting CARD DSL clipping.
    if (type == "Column" || type == "Row" || type == "Card") {
      AddString(style, "overflow", "visible", alloc);
    }
    if (type == "Column" || type == "Row" || type == "List") {
      auto refs = JsonField(source, "children");
      if (!refs) {
        throw std::runtime_error(type + " requires children");
      }
      if (refs->IsArray()) {
        for (const auto& child : refs->GetArray()) {
          if (!child.IsString()) {
            throw std::runtime_error("child ID must be string");
          }
          auto child_id = JsonString(child);
          if (!DirectChildAvailable(child_id, missing)) {
            continue;
          }
          children.PushBack(Build(child_id, alloc, rendered, stack, missing, new_actions, depth + 1,
                                  scope, scope_path, prefix),
                            alloc);
        }
      } else if (refs->IsObject()) {
        auto template_id = RequiredString(*refs, "componentId");
        auto array = Resolve(data, *refs, scope);
        if (array && !array->IsArray()) {
          throw std::runtime_error("dynamic children path must resolve to array");
        }
        if (!array) {
          missing.insert("data:" + BindingPath(*refs, scope_path));
        }
        const auto base_path = BindingPath(*refs, scope_path);
        const bool template_ready = !array || DirectChildAvailable(template_id, missing);
        if (array && template_ready) {
          for (json::SizeType index = 0; index < array->Size(); ++index) {
            auto item_path = base_path + "/" + std::to_string(index);
            auto item_prefix = "__a2ui_" + render_id + "_" + std::to_string(index) + "_";
            children.PushBack(Build(template_id, alloc, rendered, stack, missing, new_actions,
                                    depth + 1, &(*array)[index], item_path, item_prefix),
                              alloc);
          }
        }
      } else {
        throw std::runtime_error("children must be IDs or dynamic binding");
      }
      if (type == "List") {
        const auto direction = JsonField(source, "direction");
        const bool horizontal = direction && JsonString(*direction) == "horizontal";
        // A2UI children are references, not TemplateX List items/cell definitions.
        // Preserve their identities inside the existing single-content Scroll.
        J content(json::kObjectType);
        J content_style(json::kObjectType);
        const auto content_id = "__a2ui_scroll_content_" + render_id;
        rendered.insert(content_id);
        AddString(content, "id", content_id, alloc);
        AddString(content, "type", horizontal ? "Row" : "Column", alloc);
        AddString(content_style, "overflow", "visible", alloc);
        content_style.AddMember("gap", 10, alloc);
        content_style.AddMember("padding", depth == 0 ? 18 : 8, alloc);
        content.AddMember("style", std::move(content_style), alloc);
        if (!children.Empty()) {
          content.AddMember("children", std::move(children), alloc);
        }
        children.SetArray();
        children.PushBack(std::move(content), alloc);
        type = "Scroll";
        AddString(props, "orientation", horizontal ? "horizontal" : "vertical", alloc);
        AddString(style, "overflow", "hidden", alloc);
        style.AddMember("minWidth", 0, alloc);
        style.AddMember("minHeight", 0, alloc);
        style.AddMember("flexShrink", 1, alloc);
        if (!horizontal) {
          style.AddMember("maxHeight", 420, alloc);
        }
      } else {
        style.AddMember("gap", 10, alloc);
        style.AddMember("padding", depth == 0 ? 18 : 0, alloc);
      }
    } else if (type == "Card") {
      auto child = RequiredString(source, "child");
      if (!components.contains(child)) {
        throw std::runtime_error("Card child not yet available: " + child);
      }
      children.PushBack(Build(child, alloc, rendered, stack, missing, new_actions, depth + 1, scope,
                              scope_path, prefix),
                        alloc);
    } else if (type == "Text") {
      auto value = JsonField(source, "text");
      if (!value) {
        throw std::runtime_error("Text requires text");
      }
      if (value->IsObject() && !Resolve(data, *value, scope)) {
        missing.insert("data:" + BindingPath(*value, scope_path));
      }
      AddString(props, "text", BoundText(data, *value, scope, scope_path, "…"), alloc);
      style.AddMember("fontSize", id == "title" ? 22 : 15, alloc);
    } else if (type == "Image") {
      auto url = JsonField(source, "url");
      if (!url) {
        throw std::runtime_error("Image requires url");
      }
      AddString(props, "url", BoundText(data, *url, scope, scope_path, ""), alloc);
      if (auto description = JsonField(source, "description")) {
        AddString(props, "description", BoundText(data, *description, scope, scope_path, ""),
                  alloc);
      }
      if (auto fit = JsonField(source, "fit")) {
        if (!fit->IsString()) {
          throw std::runtime_error("Image fit must be string");
        }
        props.AddMember("fit", Copy(*fit, alloc), alloc);
      }
      style.AddMember("aspectRatio", 1.5, alloc);
    } else if (type == "Button") {
      auto child = RequiredString(source, "child");
      auto label = Component(child);
      if (RequiredString(label, "component") != "Text") {
        throw std::runtime_error("demo Button child must be Text");
      }
      auto value = JsonField(label, "text");
      if (!value) {
        throw std::runtime_error("Button label requires text");
      }
      AddString(props, "text", BoundText(data, *value, scope, scope_path, "…"), alloc);
      auto action = JsonField(source, "action");
      if (!action || !JsonField(*action, "event")) {
        throw std::runtime_error("demo Button requires event action");
      }
      auto event = JsonField(*action, "event");
      auto context = JsonField(*event, "context");
      if (context && !BindingsReady(data, *context, scope)) {
        props.AddMember("disabled", true, alloc);
        missing.insert("event:" + render_id);
      } else {
        new_actions.emplace(render_id, ActionSource{id, scope_path});
      }
    } else {
      throw std::runtime_error("unsupported A2UI demo component: " + type);
    }
    for (auto name : {"backgroundColor", "color"}) {
      if (auto color = JsonField(source, name)) {
        style.AddMember(J(name, alloc), Copy(*color, alloc), alloc);
      }
    }
    if (auto weight = JsonField(source, "weight")) {
      style.AddMember("flexGrow", weight->GetDouble(), alloc);
    }
    AddString(node, "type", type, alloc);
    if (!props.ObjectEmpty()) {
      node.AddMember("props", std::move(props), alloc);
    }
    if (!style.ObjectEmpty()) {
      node.AddMember("style", std::move(style), alloc);
    }
    if (!children.Empty()) {
      node.AddMember("children", std::move(children), alloc);
    }
    return node;
  }

  std::string Snapshot() {
    if (components.find("root") == components.end()) {
      return "{\"ready\":false}";
    }
    json::Document result;
    result.SetObject();
    auto& alloc = result.GetAllocator();
    J definition(json::kObjectType);
    J envelope(json::kObjectType);
    std::set<std::string, std::less<>> rendered;
    std::set<std::string, std::less<>> missing;
    std::map<std::string, ActionSource, std::less<>> new_actions;
    if (!DirectChildAvailable("root", missing)) {
      actions.clear();
      return "{\"ready\":false,\"pending\":true}";
    }
    definition.AddMember("root", Build("root", alloc, rendered, {}, missing, new_actions, 0),
                         alloc);
    envelope.AddMember("template", std::move(definition), alloc);
    envelope.AddMember("data", Copy(data, alloc), alloc);
    result.AddMember("ready", true, alloc);
    result.AddMember("pending", !missing.empty(), alloc);
    if (!missing.empty()) {
      J names(json::kArrayType);
      for (const auto& id : missing) {
        names.PushBack(J(id.c_str(), alloc), alloc);
      }
      result.AddMember("missing", std::move(names), alloc);
    }
    result.AddMember("templateInput", std::move(envelope), alloc);
    actions = std::move(new_actions);
    return EncodeJson(result);
  }
};

A2UIDemoSurface::A2UIDemoSurface() : impl_(std::make_unique<Impl>()) {}

A2UIDemoSurface::~A2UIDemoSurface() = default;

std::string A2UIDemoSurface::Apply(std::string_view message) {
  const auto previous_id = impl_->surface_id;
  const auto previous_catalog = impl_->catalog_id;
  const auto previous_components = impl_->components;
  const auto previous_actions = impl_->actions;
  const auto previous_data = EncodeJson(impl_->data);
  try {
    if (message.size() > 1024 * 1024) {
      throw std::runtime_error("message exceeds 1 MiB");
    }
    json::Document input;
    input.Parse<json::kParseValidateEncodingFlag>(message.data(), message.size());
    if (input.HasParseError() || !input.IsObject()) {
      throw std::runtime_error("invalid A2UI JSON");
    }
    size_t count = 0;
    ValidateJson(input, count);
    if (RequiredString(input, "version") != "v0.9.1") {
      throw std::runtime_error("expected A2UI v0.9.1");
    }
    const J* body = nullptr;
    std::string kind;
    for (auto name : {"createSurface", "updateComponents", "updateDataModel", "deleteSurface"}) {
      if (auto candidate = JsonField(input, name)) {
        if (body) {
          throw std::runtime_error("expected exactly one A2UI message type");
        }
        body = candidate;
        kind = name;
      }
    }
    if (!body || !body->IsObject()) {
      throw std::runtime_error("missing A2UI message body");
    }
    CheckKeys(input, {"version", kind});
    auto id = RequiredString(*body, "surfaceId");
    if (kind == "createSurface") {
      CheckKeys(*body, {"surfaceId", "catalogId", "sendDataModel"});
      auto catalog = RequiredString(*body, "catalogId");
      if (catalog != kCatalog && catalog != kStyledCatalog) {
        throw std::runtime_error("unsupported A2UI Catalog");
      }
      if (auto send = JsonField(*body, "sendDataModel");
          send && (!send->IsBool() || send->GetBool())) {
        throw std::runtime_error("sendDataModel is not supported by this host");
      }
      if (!impl_->surface_id.empty()) {
        throw std::runtime_error("surface already exists");
      }
      impl_->catalog_id = catalog;
      impl_->surface_id = id;
      impl_->components.clear();
      impl_->actions.clear();
      impl_->data.SetObject();
    } else {
      if (id != impl_->surface_id || id.empty()) {
        throw std::runtime_error("unknown surfaceId");
      }
      if (kind == "deleteSurface") {
        CheckKeys(*body, {"surfaceId"});
        impl_->surface_id.clear();
        impl_->components.clear();
        impl_->actions.clear();
        impl_->data.SetObject();
        return "{\"deleted\":true}";
      }
      if (kind == "updateComponents") {
        CheckKeys(*body, {"surfaceId", "components"});
        auto values = JsonField(*body, "components");
        if (!values || !values->IsArray() || values->Empty() || values->Size() > 1000) {
          throw std::runtime_error("invalid components array");
        }
        std::set<std::string, std::less<>> ids;
        for (const auto& value : values->GetArray()) {
          ValidateComponent(value, impl_->catalog_id == kStyledCatalog);
          auto component_id = RequiredString(value, "id");
          if (!ids.insert(component_id).second) {
            throw std::runtime_error("duplicate component ID in message");
          }
          impl_->components[component_id] = EncodeJson(value);
        }
        if (impl_->components.size() > 1000) {
          throw std::runtime_error("component budget exceeded");
        }
      } else {
        CheckKeys(*body, {"surfaceId", "path", "value"});
        auto path_value = JsonField(*body, "path");
        auto path = path_value ? RequiredString(*body, "path") : std::string("/");
        if (path.empty() || path.front() != '/') {
          throw std::runtime_error("invalid data path");
        }
        auto value = JsonField(*body, "value");
        if (path == "/") {
          if (value && !value->IsObject()) {
            throw std::runtime_error("demo root data must be an object");
          }
          if (value) {
            impl_->data.CopyFrom(*value, impl_->data.GetAllocator());
          } else {
            impl_->data.SetObject();
          }
        } else {
          json::Pointer pointer(path.c_str());
          if (!pointer.IsValid()) {
            throw std::runtime_error("invalid JSON Pointer");
          }
          if (value) {
            pointer.Set(impl_->data, *value, impl_->data.GetAllocator());
          } else {
            const auto split = path.find_last_of('/');
            const auto parent_path = path.substr(0, split);
            const auto* parent = ScopeAt(impl_->data, parent_path);
            if (parent && parent->IsArray()) {
              pointer.Set(impl_->data, J(), impl_->data.GetAllocator());
            } else {
              pointer.Erase(impl_->data);
            }
          }
        }
      }
    }
    return impl_->Snapshot();
  } catch (const std::exception& error) {
    impl_->surface_id = previous_id;
    impl_->catalog_id = previous_catalog;
    impl_->components = previous_components;
    impl_->actions = previous_actions;
    impl_->data.Parse(previous_data.c_str());
    return EncodeErrorJson(error.what());
  }
}

std::string A2UIDemoSurface::Event(std::string_view component_id) const {
  try {
    auto selected = impl_->actions.find(std::string(component_id));
    if (selected == impl_->actions.end()) {
      throw std::runtime_error("inactive or unknown Button");
    }
    auto source = impl_->Component(selected->second.component_id);
    if (RequiredString(source, "component") != "Button") {
      throw std::runtime_error("component is not Button");
    }
    auto action = JsonField(source, "action");
    auto event = action ? JsonField(*action, "event") : nullptr;
    if (!event) {
      throw std::runtime_error("Button has no event");
    }
    auto name = RequiredString(*event, "name");
    json::Document result;
    result.SetObject();
    auto& alloc = result.GetAllocator();
    AddString(result, "name", name, alloc);
    AddString(result, "surfaceId", impl_->surface_id, alloc);
    AddString(result, "sourceComponentId", component_id, alloc);
    auto scope = ScopeAt(impl_->data, selected->second.scope_path);
    if (auto context = JsonField(*event, "context")) {
      result.AddMember("context", ResolveContext(impl_->data, *context, scope, alloc), alloc);
    } else {
      result.AddMember("context", J(json::kObjectType), alloc);
    }
    return EncodeJson(result);
  } catch (const std::exception& error) {
    return EncodeErrorJson(error.what());
  }
}
}  // namespace templatex
