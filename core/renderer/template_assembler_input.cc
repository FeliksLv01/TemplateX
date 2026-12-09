#include <algorithm>
#include <cctype>

#include "core/base/logging.h"
#include "core/base/parse_utils.h"
#include "core/renderer/template_assembler_internal.h"
#include "core/value/json_value.h"

namespace templatex::assembler_internal {

namespace json = templatex_rapidjson;
using J = json::Value;

[[noreturn]] void Fail(std::string message) { throw Failure{std::move(message)}; }

static std::string Text(const J& v, const char* key) {
  auto p = JsonField(v, key);
  return p && p->IsString() ? JsonString(*p) : std::string();
}

std::string Error(const std::string& message) {
  Log(LogLevel::kError, message);
  return EncodeErrorJson(message.c_str());
}

static void Validate(const J& v, size_t& count, size_t depth = 0, size_t limit = 10000) {
  if (++count > limit || depth > 32) {
    Fail("JSON budget exceeded");
  }
  if (v.IsNumber() && !IsSafeNumber(v.GetDouble())) {
    Fail("invalid or unsafe number");
  }
  if (v.IsArray()) {
    for (auto& x : v.GetArray()) {
      Validate(x, count, depth + 1, limit);
    }
  }
  if (v.IsObject()) {
    std::set<std::string_view> keys;
    for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) {
      if (!keys.insert(JsonStringView(i->name)).second) {
        Fail("duplicate JSON key");
      }
      Validate(i->value, count, depth + 1, limit);
    }
  }
}

static json::Document Parse(std::string_view input, bool business_data) {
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

static std::string Source(const J& v) {
  if (!v.IsString()) {
    return {};
  }
  auto s = JsonString(v);
  if (!s.starts_with("${")) {
    return {};
  }
  if (!s.ends_with("}") || s.size() <= 3) {
    Fail("expression must occupy the entire value");
  }
  return s.substr(2, s.size() - 3);
}

using ExpressionIndices = std::map<std::string, uint32_t, std::less<>>;
static void CompileValues(const J& v, ExpressionTable& cache, ExpressionIndices& indices) {
  auto source = Source(v);
  if (!source.empty() && !indices.contains(source)) {
    if (cache.expressions.size() >= 256) {
      Fail("expression cache budget exceeded");
    }
    std::shared_ptr<const CompiledExpression> compiled;
    auto status = CompiledExpression::Compile(source, &compiled);
    if (!status.ok()) {
      Fail(status.message());
    }
    indices.emplace(source, cache.expressions.size());
    cache.Add(std::move(compiled));
  }
  if (v.IsArray()) {
    for (auto& x : v.GetArray()) {
      CompileValues(x, cache, indices);
    }
  }
  if (v.IsObject()) {
    for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) {
      CompileValues(i->value, cache, indices);
    }
  }
}

static IRValue ReadValue(const J& value, const ExpressionIndices& indices) {
  if (value.IsString()) {
    auto source = Source(value);
    if (!source.empty()) {
      return {ExprRef{indices.at(source)}};
    }
    return {Value(JsonString(value))};
  }
  if (value.IsArray()) {
    IRValue::Array array;
    for (const auto& item : value.GetArray()) {
      array.push_back(ReadValue(item, indices));
    }
    return {std::move(array)};
  }
  if (value.IsObject()) {
    IRValue::Object object;
    for (const auto& m : value.GetObject()) {
      object.emplace_back(JsonString(m.name), ReadValue(m.value, indices));
    }
    return {std::move(object)};
  }
  return {ValueFromJson(value)};
}

static IRValue ParseValue(const J& v, const ExpressionIndices& indices) {
  auto value = ReadValue(v, indices);
  value.PrepareBinding();
  return value;
}

static void Keys(const J& v, std::initializer_list<std::string_view> allowed) {
  if (!v.IsObject()) {
    Fail("expected object");
  }
  for (auto i = v.MemberBegin(); i != v.MemberEnd(); ++i) {
    auto name = JsonString(i->name);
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
  const auto type = ParseEnum<SchemaType>(expected);
  return (type == SchemaType::kString && value.Is<std::string>()) ||
         (type == SchemaType::kNumber && value.Is<double>()) ||
         (type == SchemaType::kBoolean && value.Is<bool>()) ||
         (type == SchemaType::kObject && value.Is<Value::Object>()) ||
         (type == SchemaType::kArray && value.Is<Value::Array>());
}

bool ValidTypeName(const std::string& name) {
  return !name.empty() && name.size() <= 64 &&
         (std::isalpha(static_cast<unsigned char>(name.front())) || name.front() == '_') &&
         std::all_of(name.begin(), name.end(),
                     [](unsigned char c) { return std::isalnum(c) || c == '_'; });
}

static IRListener ReadListener(const J& source, bool gesture, bool target,
                               const ExpressionIndices& indices) {
  if (gesture && target) {
    Keys(source, {"action", "params", "actions", "capture", "stopPropagation"});
  } else if (gesture) {
    Keys(source, {"action", "params", "actions", "stopPropagation"});
  } else {
    Keys(source, {"action", "params", "actions"});
  }
  IRListener listener;
  auto params = JsonField(source, "params");
  if (auto actions = JsonField(source, "actions")) {
    if (!actions->IsArray() || params || JsonField(source, "action")) {
      Fail("actions requires a separate array of steps");
    }
    listener.actions.emplace();
    for (const auto& step : actions->GetArray()) {
      Keys(step, {"type", "when", "params"});
      auto& action = listener.actions->emplace_back();
      auto type = Text(step, "type");
      if (type.empty()) {
        Fail("action step requires nonempty type");
      }
      action.type = std::move(type);
      if (auto when = JsonField(step, "when")) {
        if (!when->IsBool() && Source(*when).empty()) {
          Fail("when requires a boolean expression");
        }
        action.when = ParseValue(*when, indices);
      }
      if (auto p = JsonField(step, "params")) {
        if (!p->IsObject() && Source(*p).empty()) {
          Fail("params requires an object expression");
        }
        action.params = ParseValue(*p, indices);
      }
    }
  } else if (params || JsonField(source, "action")) {
    if (!params || Text(source, "action") != "set") {
      Fail("event requires set action and params");
    }
    listener.params = ParseValue(*params, indices);
  } else if (!JsonField(source, "capture")) {
    Fail("event requires a listener");
  }
  if (auto stop = JsonField(source, "stopPropagation")) {
    if (!stop->IsBool()) {
      Fail("stopPropagation must be boolean");
    }
    listener.stop = stop->GetBool();
  }
  return listener;
}

static IRValue::Object ParseProperties(const J& object, const ExpressionIndices& indices) {
  IRValue::Object fields;
  for (const auto& m : object.GetObject()) {
    fields.emplace_back(JsonString(m.name), ParseValue(m.value, indices));
  }
  return fields;
}

static IRCell ParseCell(const J& value, const ExpressionIndices& indices) {
  IRCell cell;
  try {
    Keys(value, {"component", "props"});
    cell.component = Text(value, "component");
    if (auto props = JsonField(value, "props")) {
      cell.valid_props = props->IsObject();
      if (cell.valid_props) {
        cell.props = ParseProperties(*props, indices);
      }
    }
  } catch (const Failure& failure) {
    cell.error = failure.message;
  }
  return cell;
}

static IRNode ParseNode(const J& value, const ExpressionIndices& indices) {
  IRNode n;
  try {
    n.id = Text(value, "id");
    n.type_name = Text(value, "type");
    if (n.type_name == kCompositeType) {
      Keys(value, {"id", "type", "component", "props", "style"});
    } else {
      Keys(value, {"id", "type", "props", "style", "events", "children", "template", "cells"});
    }
    if (JsonField(value, "component")) {
      n.component = Text(value, "component");
    }
    for (auto field : {"props", "style"}) {
      if (auto group = JsonField(value, field)) {
        if (!group->IsObject()) {
          if (n.type_name == kCompositeType) {
            Fail("component " + std::string(field) + " must be object");
          }
          Fail(n.id + "." + field + " must be object");
        }
        auto& dest = std::string_view(field) == "props" ? n.props : n.style;
        dest = ParseProperties(*group, indices);
      }
    }
    if (auto events = JsonField(value, "events")) {
      if (!events->IsObject()) {
        Fail("expected object");
      }
      const bool builtin = FindComponent(n.type_name) != nullptr;
      if (builtin) {
        Keys(*events, {"press", "longPress", "load", "error", "input", "change", "changeEnd"});
      }
      for (auto& m : events->GetObject()) {
        auto name = JsonString(m.name);
        if (!builtin && !ValidTypeName(name)) {
          Fail("unsupported field: " + name);
        }
        IREvent event;
        event.target = ReadListener(m.value, IsGestureEvent(name), true, indices);
        if (auto capture = JsonField(m.value, "capture")) {
          event.capture = ReadListener(*capture, true, false, indices);
        }
        n.events.emplace_back(name, std::move(event));
      }
    }
    if (auto children = JsonField(value, "children")) {
      if (!children->IsArray()) {
        Fail("invalid children");
      }
      n.children.emplace();
      for (const auto& child : children->GetArray()) {
        n.children->push_back(ParseNode(child, indices));
      }
    }
    if (auto model = JsonField(value, "template")) {
      n.template_node = std::make_unique<IRNode>(ParseNode(*model, indices));
    }
    if (auto cells = JsonField(value, "cells")) {
      if (!cells->IsObject()) {
        Fail("List cells must be a nonempty object (max 64)");
      }
      n.cells.emplace();
      for (const auto& m : cells->GetObject()) {
        n.cells->emplace(JsonString(m.name), ParseCell(m.value, indices));
      }
    }
  } catch (const Failure& failure) {
    n.error = failure.message;
  }
  return n;
}

static DecodedTemplate ParseTemplate(const J& definition) {
  DecodedTemplate ir;
  ExpressionIndices indices;
  CompileValues(definition, ir.bindings, indices);
  Keys(definition, {"root", "components"});
  auto root = JsonField(definition, "root");
  if (!root) {
    Fail("template.root and object data required");
  }
  ir.root = ParseNode(*root, indices);
  if (auto components = JsonField(definition, "components")) {
    if (!components->IsObject() || components->MemberCount() > 64) {
      Fail("template.components must be object (max 64)");
    }
    ir.components.emplace();
    for (const auto& m : components->GetObject()) {
      auto name = JsonString(m.name);
      Keys(m.value, {"root", "props"});
      auto node = JsonField(m.value, "root");
      if (!node || !node->IsObject()) {
        Fail("component root must be object: " + name);
      }
      auto& component = (*ir.components)[name];
      component.root = ParseNode(*node, indices);
      if (auto props = JsonField(m.value, "props")) {
        if (!props->IsObject() || props->MemberCount() > 64) {
          Fail("component props must be object (max 64)");
        }
        for (const auto& p : props->GetObject()) {
          if (!p.value.IsString()) {
            Fail("invalid component prop definition");
          }
          component.props.emplace_back(JsonString(p.name), JsonString(p.value));
        }
      }
    }
  }
  return ir;
}

Value ParseInput(std::string_view input, bool business_data) {
  return ValueFromJson(Parse(input, business_data));
}

std::pair<DecodedTemplate, Value> ParseEnvelope(std::string_view input) {
  auto envelope = Parse(input, true);
  Keys(envelope, {"template", "data"});
  auto def = JsonField(envelope, "template");
  auto data = JsonField(envelope, "data");
  if (!def || !data) {
    Fail("load requires separate template and data");
  }
  size_t count = 0;
  Validate(*def, count);
  return {ParseTemplate(*def), ValueFromJson(*data)};
}

void Keys(const Value& value, std::initializer_list<std::string_view> allowed) {
  auto fields = value.As<Value::Object>();
  if (!fields) {
    Fail("expected object");
  }
  for (const auto& [name, item] : *fields) {
    if (std::find(allowed.begin(), allowed.end(), name) == allowed.end()) {
      Fail("unsupported field: " + name);
    }
  }
}

std::string EncodeOutput(const Value& value) {
  json::StringBuffer buffer;
  json::Writer<json::StringBuffer> writer(buffer);
  WriteJsonValue(writer, value);
  return {buffer.GetString(), buffer.GetSize()};
}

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

}  // namespace templatex::assembler_internal
