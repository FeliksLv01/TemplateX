#include "core/binary/decoded_template.h"

#include <algorithm>

namespace templatex {
std::string EscapePointerSegment(std::string_view key) {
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

static ThemeReference ThemeReferenceFromPath(const std::vector<std::string>& keys) {
  const bool color = keys.size() == 3 && keys[0] == "theme" && keys[1] == "color";
  const bool font = keys.size() == 4 && keys[0] == "theme" && keys[1] == "font" &&
                    (keys[3] == "fontSize" || keys[3] == "fontWeight" || keys[3] == "lineHeight");
  if (!color && !font) {
    return {};
  }
  ThemeReference reference{keys, {}};
  for (const auto& key : keys) {
    reference.path += "/" + EscapePointerSegment(key);
  }
  return reference;
}

void ExpressionTable::Add(std::shared_ptr<const CompiledExpression> expression) {
  theme_references.push_back(ThemeReferenceFromPath(expression->StaticMemberPath()));
  expressions.push_back(std::move(expression));
}

void IRValue::PrepareBinding() {
  if (auto v = literal()) {
    auto text = v->AsString();
    if (text && text->starts_with("$${") && text->ends_with("}")) {
      data = Value(std::string(text->substr(1)));
    }
  } else if (auto array = std::get_if<Array>(&data)) {
    for (auto& item : *array) {
      item.PrepareBinding();
    }
    if (std::all_of(array->begin(), array->end(),
                    [](const auto& item) { return item.literal(); })) {
      Value::Array values;
      values.reserve(array->size());
      for (const auto& item : *array) {
        values.push_back(*item.literal());
      }
      data = Value(std::move(values));
    }
  } else if (auto object = std::get_if<Object>(&data)) {
    for (auto& [key, item] : *object) {
      item.PrepareBinding();
    }
    if (std::all_of(object->begin(), object->end(),
                    [](const auto& entry) { return entry.second.literal(); })) {
      Value::Object values;
      for (auto& [key, item] : *object) {
        values.emplace(std::move(key), *item.literal());
      }
      data = Value(std::move(values));
    }
  }
}
}  // namespace templatex
