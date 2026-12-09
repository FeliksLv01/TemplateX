#ifndef TEMPLATEX_CORE_VALUE_JSON_VALUE_H_
#define TEMPLATEX_CORE_VALUE_JSON_VALUE_H_

#include <type_traits>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "core/base/string_enum.h"
#include "core/value/value.h"

namespace templatex {
inline std::string_view JsonStringView(const templatex_rapidjson::Value& v) {
  return {v.GetString(), v.GetStringLength()};
}

inline std::string JsonString(const templatex_rapidjson::Value& v) {
  return std::string(JsonStringView(v));
}

inline const templatex_rapidjson::Value* JsonField(const templatex_rapidjson::Value& v,
                                                   const char* key) {
  if (!v.IsObject()) {
    return nullptr;
  }
  auto it = v.FindMember(key);
  return it == v.MemberEnd() ? nullptr : &it->value;
}

inline std::string EncodeJson(const templatex_rapidjson::Value& v) {
  templatex_rapidjson::StringBuffer buffer;
  templatex_rapidjson::Writer writer(buffer);
  v.Accept(writer);
  return {buffer.GetString(), buffer.GetSize()};
}

inline std::string EncodeErrorJson(std::string_view message) {
  templatex_rapidjson::StringBuffer buffer;
  templatex_rapidjson::Writer writer(buffer);
  writer.StartObject();
  writer.Key("error");
  writer.String(message.empty() ? "" : message.data(), message.size());
  writer.EndObject();
  return {buffer.GetString(), buffer.GetSize()};
}

template <class Writer>
void WriteJsonValue(Writer& w, const Value& value) {
  value.Visit([&](std::monostate) { w.Null(); }, [&](bool v) { w.Bool(v); },
              [&](double v) { w.Double(v); },
              [&](const std::string& v) { w.String(v.data(), v.size()); },
              [&](const Value::Array& items) {
                w.StartArray();
                for (const auto& item : items) {
                  WriteJsonValue(w, item);
                }
                w.EndArray();
              },
              [&](const Value::Object& fields) {
                w.StartObject();
                for (const auto& [key, item] : fields) {
                  w.Key(key.data(), key.size());
                  WriteJsonValue(w, item);
                }
                w.EndObject();
              });
}

template <class Writer, class T>
void WriteJsonField(Writer& w, std::string_view key, const T& value) {
  w.Key(key.empty() ? "" : key.data(), key.size());
  if constexpr (std::is_same_v<T, Value>) {
    WriteJsonValue(w, value);
  } else if constexpr (std::is_same_v<T, bool>) {
    w.Bool(value);
  } else if constexpr (std::is_integral_v<T> && std::is_signed_v<T>) {
    w.Int64(value);
  } else if constexpr (std::is_integral_v<T>) {
    w.Uint64(value);
  } else if constexpr (std::is_floating_point_v<T>) {
    w.Double(value);
  } else if constexpr (NamedEnum<T>) {
    const std::string_view text = EnumName(value);
    w.String(text.empty() ? "" : text.data(), text.size());
  } else {
    const std::string_view text = value;
    w.String(text.empty() ? "" : text.data(), text.size());
  }
}

inline templatex_rapidjson::Value ValueToJson(const Value& v,
                                              templatex_rapidjson::Document::AllocatorType& a) {
  namespace json = templatex_rapidjson;
  using J = json::Value;
  if (v.is_null()) {
    return J();
  }
  if (auto p = v.As<bool>()) {
    return J(*p);
  }
  if (auto p = v.As<double>()) {
    return J(*p);
  }
  if (auto p = v.As<std::string>()) {
    return J(p->data(), static_cast<json::SizeType>(p->size()), a);
  }
  if (auto p = v.As<Value::Array>()) {
    J out(json::kArrayType);
    for (auto& x : *p) {
      out.PushBack(ValueToJson(x, a), a);
    }
    return out;
  }
  J out(json::kObjectType);
  for (auto& [k, x] : *v.As<Value::Object>()) {
    out.AddMember(J(k.data(), static_cast<json::SizeType>(k.size()), a), ValueToJson(x, a), a);
  }
  return out;
}

inline Value ValueFromJson(const templatex_rapidjson::Value& v) {
  if (v.IsNull()) {
    return {};
  }
  if (v.IsBool()) {
    return Value(v.GetBool());
  }
  if (v.IsNumber()) {
    return Value(v.GetDouble());
  }
  if (v.IsString()) {
    return Value(JsonString(v));
  }
  if (v.IsArray()) {
    Value::Array items;
    items.reserve(v.Size());
    for (auto& child : v.GetArray()) {
      items.push_back(ValueFromJson(child));
    }
    return Value(std::move(items));
  }
  Value::Object fields;
  for (auto& m : v.GetObject()) {
    fields.emplace(JsonString(m.name), ValueFromJson(m.value));
  }
  return Value(std::move(fields));
}
}  // namespace templatex

#endif  // TEMPLATEX_CORE_VALUE_JSON_VALUE_H_
