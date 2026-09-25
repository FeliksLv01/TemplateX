#include "core/renderer/dom/element.h"

namespace templatex {

Value::Object ElementData::Props() const {
  if (type == ComponentType::kCustom) return custom_props;
  Value::Object values;
  if (type == ComponentType::kText || type == ComponentType::kButton) values.emplace("text", Value(text));
  if (type == ComponentType::kButton) values.emplace("disabled", Value(disabled));
  if (type == ComponentType::kImage) {
    values.emplace("url", Value(url)); values.emplace("description", Value(description)); values.emplace("fit", Value(fit));
  }
  return values;
}

Value::Object ElementData::Style() const {
  Value::Object values;
  auto dimension = [&](const char* name, const std::optional<float>& value) { if (value) values.emplace(name, Value(double(*value))); };
  dimension("width", layout.width); dimension("height", layout.height);
  dimension("minWidth", layout.min_width); dimension("minHeight", layout.min_height);
  dimension("maxWidth", layout.max_width); dimension("maxHeight", layout.max_height);
  dimension("aspectRatio", layout.aspect_ratio);
  values.emplace("flexGrow", Value(double(layout.flex_grow)));
  values.emplace("flexShrink", Value(double(layout.flex_shrink)));
  values.emplace("flexDirection", Value(std::string(layout.flex_direction == FlexDirection::kRow ? "row" : "column")));
  values.emplace("padding", Value(double(layout.padding))); values.emplace("gap", Value(double(layout.gap)));
  if (type == ComponentType::kText || type == ComponentType::kButton) {
    values.emplace("fontSize", Value(double(font_size))); values.emplace("fontWeight", Value(double(font_weight)));
    values.emplace("maxLines", Value(double(max_lines)));
  }
  return values;
}

Status ElementData::ApplyProperty(PropertyDomain domain, std::string_view name, const std::optional<Value>& value) {
  if (domain == PropertyDomain::kProps && type == ComponentType::kCustom) {
    if (value) custom_props.insert_or_assign(std::string(name), *value); else custom_props.erase(std::string(name));
    return Status::Ok();
  }
  // This is an internal resolved style, not a new public DSL property.
  if (domain == PropertyDomain::kStyle && name == "flexDirection") {
    if (!value) { layout.flex_direction = FlexDirection::kColumn; return Status::Ok(); }
    auto text = std::get_if<std::string>(&value->storage());
    if (!text || (*text != "row" && *text != "column")) return Status::InvalidArgument("invalid flex direction");
    layout.flex_direction = *text == "row" ? FlexDirection::kRow : FlexDirection::kColumn;
    return Status::Ok();
  }
  const auto* property = FindProperty(type, domain, name);
  if (!property || property->id == PropertyId::kItems) return Status::InvalidArgument("unsupported resolved property");
  if (value) {
    std::string error;
    if (!ValidateProperty(*property, *value, &error)) return Status::InvalidArgument(error);
  }
  const ElementData defaults;
  const auto id = property->id;
  if (id == PropertyId::kText) text = value ? std::get<std::string>(value->storage()) : defaults.text;
  else if (id == PropertyId::kUrl) url = value ? std::get<std::string>(value->storage()) : defaults.url;
  else if (id == PropertyId::kDescription) description = value ? std::get<std::string>(value->storage()) : defaults.description;
  else if (id == PropertyId::kFit) fit = value ? std::get<std::string>(value->storage()) : defaults.fit;
  else if (id == PropertyId::kDisabled) disabled = value ? std::get<bool>(value->storage()) : defaults.disabled;
  else {
    const float number = value ? static_cast<float>(std::get<double>(value->storage())) : 0;
    switch (id) {
      case PropertyId::kFontSize: font_size = value ? number : defaults.font_size; break;
      case PropertyId::kFontWeight: font_weight = value ? static_cast<int>(number) : defaults.font_weight; break;
      case PropertyId::kMaxLines: max_lines = value ? static_cast<int>(number) : defaults.max_lines; break;
      case PropertyId::kWidth: layout.width = value ? std::optional<float>(number) : std::nullopt; break;
      case PropertyId::kHeight: layout.height = value ? std::optional<float>(number) : std::nullopt; break;
      case PropertyId::kMinWidth: layout.min_width = value ? std::optional<float>(number) : std::nullopt; break;
      case PropertyId::kMinHeight: layout.min_height = value ? std::optional<float>(number) : std::nullopt; break;
      case PropertyId::kMaxWidth: layout.max_width = value ? std::optional<float>(number) : std::nullopt; break;
      case PropertyId::kMaxHeight: layout.max_height = value ? std::optional<float>(number) : std::nullopt; break;
      case PropertyId::kAspectRatio: layout.aspect_ratio = value ? std::optional<float>(number) : std::nullopt; break;
      case PropertyId::kFlexShrink: layout.flex_shrink = value ? number : defaults.layout.flex_shrink; break;
      default: ApplyLayoutProperty(id, number, &layout); break;
    }
  }
  return Status::Ok();
}
}  // namespace templatex
