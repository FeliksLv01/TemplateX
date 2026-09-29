#include "core/renderer/dom/element.h"

namespace templatex {

Value::Object ElementData::Props() const {
  if (type == ComponentType::kCustom) return custom_props;
  Value::Object values;
  if (type == ComponentType::kText || type == ComponentType::kButton) values.emplace("text", Value(text));
  if (type == ComponentType::kButton) values.emplace("disabled", Value(disabled));
  if (type == ComponentType::kImage) {
    values.emplace("url", Value(url)); values.emplace("description", Value(description)); values.emplace("fit", Value(fit));
    if (!placeholder.empty()) values.emplace("placeholder", Value(placeholder));
    if (!load_action.empty()) values.emplace("loadAction", Value(load_action));
    if (!error_action.empty()) values.emplace("errorAction", Value(error_action));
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
  if (!background_color.empty()) values.emplace("backgroundColor", Value(background_color));
  if (!color.empty()) values.emplace("color", Value(color));
  if (type == ComponentType::kText || type == ComponentType::kButton) {
    values.emplace("fontSize", Value(double(font_size))); values.emplace("fontWeight", Value(double(font_weight)));
    values.emplace("maxLines", Value(double(max_lines)));
  }
  if (type == ComponentType::kText) {
    values.emplace("textAlign", Value(text_align));
    values.emplace("lineHeight", Value(double(line_height)));
    values.emplace("letterSpacing", Value(double(letter_spacing)));
  }
  return values;
}

Status ElementData::ApplyProperty(PropertyDomain domain, std::string_view name, const std::optional<Value>& value) {
  // Opaque event handles are emitted by the document runtime, never accepted
  // from template props. They travel through the existing property mutation.
  if (domain == PropertyDomain::kProps && type == ComponentType::kImage &&
      (name == "loadAction" || name == "errorAction")) {
    if (value && !std::get_if<std::string>(&value->storage())) return Status::InvalidArgument("invalid image event handle");
    auto& handle = name == "loadAction" ? load_action : error_action;
    handle = value ? std::get<std::string>(value->storage()) : "";
    return Status::Ok();
  }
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
  else if (id == PropertyId::kUrl || id == PropertyId::kSrc) url = value ? std::get<std::string>(value->storage()) : defaults.url;
  else if (id == PropertyId::kDescription) description = value ? std::get<std::string>(value->storage()) : defaults.description;
  else if (id == PropertyId::kFit) fit = value ? std::get<std::string>(value->storage()) : defaults.fit;
  else if (id == PropertyId::kMode) {
    if (!value) fit = defaults.fit;
    else {
      const auto& mode = std::get<std::string>(value->storage());
      fit = mode == "aspectFit" ? "contain" : mode == "aspectFill" ? "cover" : mode == "center" ? "none" : "fill";
    }
  }
  else if (id == PropertyId::kPlaceholder) placeholder = value ? std::get<std::string>(value->storage()) : defaults.placeholder;
  else if (id == PropertyId::kBackgroundColor) background_color = value ? std::get<std::string>(value->storage()) : defaults.background_color;
  else if (id == PropertyId::kColor) color = value ? std::get<std::string>(value->storage()) : defaults.color;
  else if (id == PropertyId::kTextAlign) text_align = value ? std::get<std::string>(value->storage()) : defaults.text_align;
  else if (id == PropertyId::kDisabled) disabled = value ? std::get<bool>(value->storage()) : defaults.disabled;
  else if (property->type == PropertyValueType::kDimension) {
    if (value) ApplyDimensionProperty(id, *value, &layout);
    else if (id == PropertyId::kWidth) layout.width.reset();
    else layout.height.reset();
  }
  else {
    const float number = value ? static_cast<float>(std::get<double>(value->storage())) : 0;
    switch (id) {
      case PropertyId::kFontSize: font_size = value ? number : defaults.font_size; break;
      case PropertyId::kLineHeight: line_height = value ? number : defaults.line_height; break;
      case PropertyId::kLetterSpacing: letter_spacing = value ? number : defaults.letter_spacing; break;
      case PropertyId::kFontWeight: font_weight = value ? static_cast<int>(number) : defaults.font_weight; break;
      case PropertyId::kMaxLines: max_lines = value ? static_cast<int>(number) : defaults.max_lines; break;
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
