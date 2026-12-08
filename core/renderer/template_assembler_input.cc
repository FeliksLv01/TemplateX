#include <algorithm>
#include <cctype>

#include "core/base/logging.h"
#include "core/base/parse_utils.h"
#include "core/renderer/template_assembler_internal.h"
#include "core/value/json_value.h"

namespace templatex::assembler_internal {

[[noreturn]] void Fail(std::string message) { throw Failure{std::move(message)}; }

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

std::string Text(const J& v, const char* key) {
  auto p = JsonField(v, key);
  return p && p->IsString() ? JsonString(*p) : std::string();
}

std::string Error(const std::string& message) {
  Log(LogLevel::kError, message);
  return EncodeErrorJson(message.c_str());
}

void Validate(const J& v, size_t& count, size_t depth, size_t limit) {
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

json::Document Parse(std::string_view input, bool business_data) {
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

std::string Source(const J& v) {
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

Value Evaluate(const J& v, const Value& context, const Cache& cache, size_t depth,
               std::vector<std::string>* reads) {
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
    auto s = JsonString(v);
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
      o.emplace(JsonString(i->name), Evaluate(i->value, context, cache, depth + 1, reads));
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

void Keys(const J& v, std::initializer_list<std::string_view> allowed) {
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
  return (expected == "string" && value.Is<std::string>()) ||
         (expected == "number" && value.Is<double>()) ||
         (expected == "boolean" && value.Is<bool>()) ||
         (expected == "object" && value.Is<Value::Object>()) ||
         (expected == "array" && value.Is<Value::Array>());
}

bool ValidTypeName(const std::string& name) {
  return !name.empty() && name.size() <= 64 &&
         (std::isalpha(static_cast<unsigned char>(name.front())) || name.front() == '_') &&
         std::all_of(name.begin(), name.end(),
                     [](unsigned char c) { return std::isalnum(c) || c == '_'; });
}

Listener ReadListener(const J& source, bool gesture, bool target) {
  if (gesture && target) {
    Keys(source, {"action", "params", "actions", "capture", "stopPropagation"});
  } else if (gesture) {
    Keys(source, {"action", "params", "actions", "stopPropagation"});
  } else {
    Keys(source, {"action", "params", "actions"});
  }
  Listener listener{JsonField(source, "params"), JsonField(source, "actions")};
  if (listener.actions) {
    if (!listener.actions->IsArray() || listener.params || JsonField(source, "action")) {
      Fail("actions requires a separate array of steps");
    }
    for (const auto& step : listener.actions->GetArray()) {
      Keys(step, {"type", "when", "params"});
      if (Text(step, "type").empty()) {
        Fail("action step requires nonempty type");
      }
      if (auto when = JsonField(step, "when"); when && !when->IsBool() && Source(*when).empty()) {
        Fail("when requires a boolean expression");
      }
      if (auto params = JsonField(step, "params");
          params && !params->IsObject() && Source(*params).empty()) {
        Fail("params requires an object expression");
      }
    }
  } else if (listener.params || JsonField(source, "action")) {
    if (!listener.params || Text(source, "action") != "set") {
      Fail("event requires set action and params");
    }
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
