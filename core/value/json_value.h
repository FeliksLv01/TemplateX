#ifndef TEMPLATEX_CORE_VALUE_JSON_VALUE_H_
#define TEMPLATEX_CORE_VALUE_JSON_VALUE_H_

#include <rapidjson/document.h>

#include "core/value/value.h"

namespace templatex {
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
    return Value(std::string(v.GetString(), v.GetStringLength()));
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
    fields.emplace(std::string(m.name.GetString(), m.name.GetStringLength()),
                   ValueFromJson(m.value));
  }
  return Value(std::move(fields));
}
}  // namespace templatex

#endif  // TEMPLATEX_CORE_VALUE_JSON_VALUE_H_
