#include "core/renderer/dom/element.h"

namespace templatex {
namespace {
Value SideValue(const std::optional<Value>& shorthand, const std::optional<Value>& side,
                size_t index, Value fallback) {
  if (side) return *side;
  if (!shorthand) return fallback;
  if (auto parts = std::get_if<Value::Array>(&shorthand->storage())) {
    const auto count = parts->size();
    const size_t selection = count == 1   ? 0
                             : count == 2 ? index % 2
                             : count == 3 ? (index == 3 ? 1 : index)
                                          : index;
    return (*parts)[selection];
  }
  return *shorthand;
}
}  // namespace

void ElementData::RecalculateBorder() {
  const auto& appearance = border.Get();
  for (size_t i = 0; i < 4; ++i) {
    const auto base_width = appearance.border_width ? appearance.border_width
                            : appearance.border_shorthand
                                ? std::optional(Value(appearance.border_shorthand->width))
                                : std::nullopt;
    const auto base_style = appearance.border_style ? appearance.border_style
                            : appearance.border_shorthand
                                ? std::optional(Value(appearance.border_shorthand->style))
                                : std::nullopt;
    const auto side_width = appearance.side_border_width[i] ? appearance.side_border_width[i]
                            : appearance.side_border_shorthand[i]
                                ? std::optional(Value(appearance.side_border_shorthand[i]->width))
                                : std::nullopt;
    const auto side_style = appearance.side_border_style[i] ? appearance.side_border_style[i]
                            : appearance.side_border_shorthand[i]
                                ? std::optional(Value(appearance.side_border_shorthand[i]->style))
                                : std::nullopt;
    const auto width = SideValue(base_width, side_width, i, Value(0.0));
    const auto style = SideValue(base_style, side_style, i, Value(std::string("solid")));
    const auto& keyword = std::get<std::string>(style.storage());
    layout.border[i] = keyword == "none" || keyword == "hidden"
                           ? 0.0f
                           : static_cast<float>(std::get<double>(width.storage()));
  }
}

Value::Object ElementData::BorderStyles() const {
  if (!border.HasValue()) return {};
  const auto& appearance = border.Get();
  Value::Object values;
  if (appearance.border_radius) values.emplace("borderRadius", *appearance.border_radius);
  constexpr const char* corner_names[] = {"borderTopLeftRadius", "borderTopRightRadius",
                                          "borderBottomRightRadius", "borderBottomLeftRadius"};
  for (size_t i = 0; i < appearance.corner_radius.size(); ++i)
    if (appearance.corner_radius[i]) values.emplace(corner_names[i], *appearance.corner_radius[i]);
  auto base = [&](const char* name, const std::optional<Value>& explicit_value,
                  const Value& shorthand_value) {
    if (explicit_value)
      values.emplace(name, *explicit_value);
    else if (appearance.border_shorthand)
      values.emplace(name, shorthand_value);
  };
  base("borderWidth", appearance.border_width,
       Value(appearance.border_shorthand ? appearance.border_shorthand->width : 0.0));
  base("borderColor", appearance.border_color,
       Value(appearance.border_shorthand ? appearance.border_shorthand->color : ""));
  base("borderStyle", appearance.border_style,
       Value(appearance.border_shorthand ? appearance.border_shorthand->style : ""));
  constexpr const char* width_names[] = {"borderTopWidth", "borderRightWidth", "borderBottomWidth",
                                         "borderLeftWidth"};
  constexpr const char* color_names[] = {"borderTopColor", "borderRightColor", "borderBottomColor",
                                         "borderLeftColor"};
  constexpr const char* style_names[] = {"borderTopStyle", "borderRightStyle", "borderBottomStyle",
                                         "borderLeftStyle"};
  for (size_t i = 0; i < 4; ++i) {
    const auto& declaration = appearance.side_border_shorthand[i];
    if (appearance.side_border_width[i])
      values.emplace(width_names[i], *appearance.side_border_width[i]);
    else if (declaration)
      values.emplace(width_names[i], Value(declaration->width));
    if (appearance.side_border_color[i])
      values.emplace(color_names[i], *appearance.side_border_color[i]);
    else if (declaration)
      values.emplace(color_names[i], Value(declaration->color));
    if (appearance.side_border_style[i])
      values.emplace(style_names[i], *appearance.side_border_style[i]);
    else if (declaration)
      values.emplace(style_names[i], Value(declaration->style));
  }
  return values;
}

Value::Object ElementData::Props() const {
  if (type == ComponentType::kCustom) return custom_props.Get();
  Value::Object values;
  if (type == ComponentType::kList && virtual_list) {
    values.emplace("virtualList", Value(true));
    values.emplace("listItems", list_items.Snapshot());
  }
  if (type == ComponentType::kList || type == ComponentType::kScroll)
    values.emplace("orientation", Value(list_orientation));
  if (type == ComponentType::kList || type == ComponentType::kScroll)
    values.emplace("scrollBarEnable", Value(scroll_bar_enable));
  if (type == ComponentType::kText || type == ComponentType::kButton)
    values.emplace("text", Value(text));
  if (type == ComponentType::kButton) values.emplace("disabled", Value(disabled));
  if (type == ComponentType::kCheckBox) {
    values.emplace("checked", Value(checked));
    values.emplace("indeterminate", Value(indeterminate));
    values.emplace("disabled", Value(disabled));
    values.emplace("shape", Value(shape));
    values.emplace("description", Value(description));
    if (!change_action.empty()) values.emplace("changeAction", Value(change_action));
  }
  if (type == ComponentType::kTextField) {
    values.emplace("value", Value(value));
    values.emplace("placeholder", Value(placeholder));
    values.emplace("disabled", Value(disabled));
    values.emplace("readOnly", Value(read_only));
    if (!input_action.empty()) values.emplace("inputAction", Value(input_action));
  }
  if (type == ComponentType::kImage) {
    values.emplace("url", Value(url));
    values.emplace("description", Value(description));
    values.emplace("fit", Value(fit));
    if (!placeholder.empty()) values.emplace("placeholder", Value(placeholder));
    if (!load_action.empty()) values.emplace("loadAction", Value(load_action));
    if (!error_action.empty()) values.emplace("errorAction", Value(error_action));
  }
  return values;
}

Value::Object ElementData::Style() const {
  Value::Object values;
  auto dimension = [&](const char* name, const std::optional<float>& value) {
    if (value) values.emplace(name, Value(double(*value)));
  };
  dimension("width", layout.width);
  dimension("height", layout.height);
  dimension("minWidth", layout.min_width);
  dimension("minHeight", layout.min_height);
  dimension("maxWidth", layout.max_width);
  dimension("maxHeight", layout.max_height);
  dimension("aspectRatio", layout.aspect_ratio);
  values.emplace("flexGrow", Value(double(layout.flex_grow)));
  values.emplace("flexShrink", Value(double(layout.flex_shrink)));
  values.emplace(
      "flexDirection",
      Value(std::string(layout.flex_direction == FlexDirection::kRow ? "row" : "column")));
  values.emplace("padding", Value(double(layout.padding)));
  values.emplace("gap", Value(double(layout.gap)));
  if (!background_color.empty()) values.emplace("backgroundColor", Value(background_color));
  if (border.Get().box_shadow) values.emplace("boxShadow", *border.Get().box_shadow);
  for (auto& [name, value] : BorderStyles()) values.emplace(name, value);
  values.emplace("overflow", Value(overflow));
  values.emplace("display", Value(std::string(layout.display_none ? "none" : "flex")));
  values.emplace("opacity", Value(opacity));
  values.emplace("position", Value(std::string(layout.absolute ? "absolute" : "relative")));
  const char* inset_names[] = {"top", "right", "bottom", "left"};
  for (size_t i = 0; i < 4; ++i)
    if (layout.inset[i]) values.emplace(inset_names[i], Value(double(*layout.inset[i])));
  if (type == ComponentType::kCheckBox) {
    values.emplace("checkedColor", Value(checked_color));
    values.emplace("uncheckedBorderColor", Value(unchecked_border_color));
    values.emplace("checkmarkColor", Value(checkmark_color));
    values.emplace("disabledFillColor", Value(disabled_fill_color));
  }
  if (!color.empty()) values.emplace("color", Value(color));
  if (type == ComponentType::kText || type == ComponentType::kButton ||
      type == ComponentType::kTextField) {
    values.emplace("fontSize", Value(double(font_size)));
    values.emplace("fontWeight", Value(double(font_weight)));
    if (type != ComponentType::kTextField) values.emplace("maxLines", Value(double(max_lines)));
  }
  if (type == ComponentType::kText || type == ComponentType::kTextField) {
    values.emplace("textAlign", Value(text_align));
    if (type == ComponentType::kText) values.emplace("lineHeight", Value(double(line_height)));
    values.emplace("letterSpacing", Value(double(letter_spacing)));
  }
  return values;
}

Status ElementData::ApplyProperty(PropertyDomain domain, std::string_view name,
                                  const std::optional<Value>& value) {
  if (domain == PropertyDomain::kProps && type == ComponentType::kList && name == "listItems") {
    if (value && !std::get_if<Value::Array>(&value->storage()))
      return Status::InvalidArgument("invalid virtual list items");
    list_items.Assign(value);
    return Status::Ok();
  }
  if (domain == PropertyDomain::kProps && type == ComponentType::kList && name == "virtualList") {
    if (value && !std::get_if<bool>(&value->storage()))
      return Status::InvalidArgument("invalid virtual list marker");
    virtual_list = value && std::get<bool>(value->storage());
    return Status::Ok();
  }
  if (domain == PropertyDomain::kProps &&
      (type == ComponentType::kList || type == ComponentType::kScroll) && name == "orientation") {
    if (value && (!std::get_if<std::string>(&value->storage()) ||
                  (std::get<std::string>(value->storage()) != "vertical" &&
                   std::get<std::string>(value->storage()) != "horizontal")))
      return Status::InvalidArgument("invalid list orientation");
    list_orientation = value ? std::get<std::string>(value->storage()) : "vertical";
    layout.flex_direction =
        list_orientation == "horizontal" ? FlexDirection::kRow : FlexDirection::kColumn;
    return Status::Ok();
  }
  if (domain == PropertyDomain::kProps && type == ComponentType::kTextField &&
      name == "inputAction") {
    if (value && !std::get_if<std::string>(&value->storage()))
      return Status::InvalidArgument("invalid input event handle");
    input_action = value ? std::get<std::string>(value->storage()) : "";
    return Status::Ok();
  }
  if (domain == PropertyDomain::kProps && type == ComponentType::kCheckBox &&
      name == "changeAction") {
    if (value && !std::get_if<std::string>(&value->storage()))
      return Status::InvalidArgument("invalid change event handle");
    change_action = value ? std::get<std::string>(value->storage()) : "";
    return Status::Ok();
  }
  // Opaque event handles are emitted by the instance runtime, never accepted
  // from template props. They travel through the existing property mutation.
  if (domain == PropertyDomain::kProps && type == ComponentType::kImage &&
      (name == "loadAction" || name == "errorAction")) {
    if (value && !std::get_if<std::string>(&value->storage()))
      return Status::InvalidArgument("invalid image event handle");
    auto& handle = name == "loadAction" ? load_action : error_action;
    handle = value ? std::get<std::string>(value->storage()) : "";
    return Status::Ok();
  }
  if (domain == PropertyDomain::kProps && type == ComponentType::kCustom) {
    if (value)
      custom_props.Write().insert_or_assign(std::string(name), *value);
    else
      custom_props.Write().erase(std::string(name));
    return Status::Ok();
  }
  // This is an internal resolved style, not a new public DSL property.
  if (domain == PropertyDomain::kStyle && name == "flexDirection") {
    if (!value) {
      layout.flex_direction = FlexDirection::kColumn;
      return Status::Ok();
    }
    auto text = std::get_if<std::string>(&value->storage());
    if (!text || (*text != "row" && *text != "column"))
      return Status::InvalidArgument("invalid flex direction");
    layout.flex_direction = *text == "row" ? FlexDirection::kRow : FlexDirection::kColumn;
    return Status::Ok();
  }
  const auto* property = FindProperty(type, domain, name);
  if (!property || property->id == PropertyId::kItems)
    return Status::InvalidArgument("unsupported resolved property");
  if (value) {
    std::string error;
    if (!ValidateProperty(*property, *value, &error)) return Status::InvalidArgument(error);
  }
  const ElementData defaults;
  const auto id = property->id;
  if (id == PropertyId::kScrollBarEnable)
    scroll_bar_enable = value ? std::get<bool>(value->storage()) : defaults.scroll_bar_enable;
  else if (id == PropertyId::kText)
    text = value ? std::get<std::string>(value->storage()) : defaults.text;
  else if (id == PropertyId::kUrl || id == PropertyId::kSrc)
    url = value ? std::get<std::string>(value->storage()) : defaults.url;
  else if (id == PropertyId::kDescription)
    description = value ? std::get<std::string>(value->storage()) : defaults.description;
  else if (id == PropertyId::kFit)
    fit = value ? std::get<std::string>(value->storage()) : defaults.fit;
  else if (id == PropertyId::kMode) {
    if (!value)
      fit = defaults.fit;
    else {
      const auto& mode = std::get<std::string>(value->storage());
      fit = mode == "aspectFit"    ? "contain"
            : mode == "aspectFill" ? "cover"
            : mode == "center"     ? "none"
                                   : "fill";
    }
  } else if (id == PropertyId::kPlaceholder)
    placeholder = value ? std::get<std::string>(value->storage()) : defaults.placeholder;
  else if (id == PropertyId::kBackgroundColor)
    background_color = value ? std::get<std::string>(value->storage()) : defaults.background_color;
  else if (id == PropertyId::kDisplay)
    layout.display_none = value && std::get<std::string>(value->storage()) == "none";
  else if (id == PropertyId::kPosition)
    layout.absolute = value && std::get<std::string>(value->storage()) == "absolute";
  else if (property->type == PropertyValueType::kOffset) {
    const size_t side = id == PropertyId::kTop      ? 0
                        : id == PropertyId::kRight  ? 1
                        : id == PropertyId::kBottom ? 2
                                                    : 3;
    layout.inset[side] =
        value ? std::optional<float>(std::get<double>(value->storage())) : std::nullopt;
  } else if (id == PropertyId::kOpacity)
    opacity = value ? std::get<double>(value->storage()) : defaults.opacity;
  else if (id == PropertyId::kOverflow)
    overflow = value ? std::get<std::string>(value->storage()) : defaults.overflow;
  else if (id == PropertyId::kBoxShadow)
    border.Write().box_shadow = value;
  else if (id == PropertyId::kBorderRadius)
    border.Write().border_radius = value;
  else if (id == PropertyId::kBorderTopLeftRadius)
    border.Write().corner_radius[0] = value;
  else if (id == PropertyId::kBorderTopRightRadius)
    border.Write().corner_radius[1] = value;
  else if (id == PropertyId::kBorderBottomRightRadius)
    border.Write().corner_radius[2] = value;
  else if (id == PropertyId::kBorderBottomLeftRadius)
    border.Write().corner_radius[3] = value;
  else if (id == PropertyId::kBorderWidth) {
    border.Write().border_width = value;
    RecalculateBorder();
  } else if (id == PropertyId::kBorderColor)
    border.Write().border_color = value;
  else if (id == PropertyId::kBorderStyle) {
    border.Write().border_style = value;
    RecalculateBorder();
  } else if (id == PropertyId::kBorder) {
    border.Write().border_shorthand =
        value ? ParseBorderShorthand(std::get<std::string>(value->storage())) : std::nullopt;
    RecalculateBorder();
  } else if (id == PropertyId::kBorderTop || id == PropertyId::kBorderRight ||
             id == PropertyId::kBorderBottom || id == PropertyId::kBorderLeft) {
    const size_t side = id == PropertyId::kBorderTop      ? 0
                        : id == PropertyId::kBorderRight  ? 1
                        : id == PropertyId::kBorderBottom ? 2
                                                          : 3;
    border.Write().side_border_shorthand[side] =
        value ? ParseBorderShorthand(std::get<std::string>(value->storage())) : std::nullopt;
    RecalculateBorder();
  } else if (id == PropertyId::kBorderTopWidth || id == PropertyId::kBorderRightWidth ||
             id == PropertyId::kBorderBottomWidth || id == PropertyId::kBorderLeftWidth) {
    const size_t side = id == PropertyId::kBorderTopWidth      ? 0
                        : id == PropertyId::kBorderRightWidth  ? 1
                        : id == PropertyId::kBorderBottomWidth ? 2
                                                               : 3;
    border.Write().side_border_width[side] = value;
    RecalculateBorder();
  } else if (id == PropertyId::kBorderTopColor || id == PropertyId::kBorderRightColor ||
             id == PropertyId::kBorderBottomColor || id == PropertyId::kBorderLeftColor) {
    const size_t side = id == PropertyId::kBorderTopColor      ? 0
                        : id == PropertyId::kBorderRightColor  ? 1
                        : id == PropertyId::kBorderBottomColor ? 2
                                                               : 3;
    border.Write().side_border_color[side] = value;
  } else if (id == PropertyId::kBorderTopStyle || id == PropertyId::kBorderRightStyle ||
             id == PropertyId::kBorderBottomStyle || id == PropertyId::kBorderLeftStyle) {
    const size_t side = id == PropertyId::kBorderTopStyle      ? 0
                        : id == PropertyId::kBorderRightStyle  ? 1
                        : id == PropertyId::kBorderBottomStyle ? 2
                                                               : 3;
    border.Write().side_border_style[side] = value;
    RecalculateBorder();
  } else if (id == PropertyId::kColor)
    color = value ? std::get<std::string>(value->storage()) : defaults.color;
  else if (id == PropertyId::kTextAlign)
    text_align = value ? std::get<std::string>(value->storage()) : defaults.text_align;
  else if (id == PropertyId::kChecked)
    checked = value ? std::get<bool>(value->storage()) : defaults.checked;
  else if (id == PropertyId::kIndeterminate)
    indeterminate = value ? std::get<bool>(value->storage()) : defaults.indeterminate;
  else if (id == PropertyId::kShape)
    shape = value ? std::get<std::string>(value->storage()) : defaults.shape;
  else if (id == PropertyId::kCheckedColor)
    checked_color = value ? std::get<std::string>(value->storage()) : defaults.checked_color;
  else if (id == PropertyId::kUncheckedBorderColor)
    unchecked_border_color =
        value ? std::get<std::string>(value->storage()) : defaults.unchecked_border_color;
  else if (id == PropertyId::kCheckmarkColor)
    checkmark_color = value ? std::get<std::string>(value->storage()) : defaults.checkmark_color;
  else if (id == PropertyId::kDisabledFillColor)
    disabled_fill_color =
        value ? std::get<std::string>(value->storage()) : defaults.disabled_fill_color;
  else if (id == PropertyId::kValue)
    this->value = value ? std::get<std::string>(value->storage()) : defaults.value;
  else if (id == PropertyId::kReadOnly)
    read_only = value ? std::get<bool>(value->storage()) : defaults.read_only;
  else if (id == PropertyId::kDisabled)
    disabled = value ? std::get<bool>(value->storage()) : defaults.disabled;
  else if (property->type == PropertyValueType::kDimension) {
    if (value)
      ApplyDimensionProperty(id, *value, &layout);
    else if (id == PropertyId::kWidth)
      layout.width = type == ComponentType::kCheckBox ? std::optional<float>(20) : std::nullopt;
    else
      layout.height = type == ComponentType::kCheckBox ? std::optional<float>(20) : std::nullopt;
  } else {
    const float number = value ? static_cast<float>(std::get<double>(value->storage())) : 0;
    switch (id) {
      case PropertyId::kFontSize:
        font_size = value ? number : defaults.font_size;
        break;
      case PropertyId::kLineHeight:
        line_height = value ? number : defaults.line_height;
        break;
      case PropertyId::kLetterSpacing:
        letter_spacing = value ? number : defaults.letter_spacing;
        break;
      case PropertyId::kFontWeight:
        font_weight = value ? static_cast<int>(number) : defaults.font_weight;
        break;
      case PropertyId::kMaxLines:
        max_lines = value ? static_cast<int>(number) : defaults.max_lines;
        break;
      case PropertyId::kMinWidth:
        layout.min_width = value ? std::optional<float>(number) : std::nullopt;
        break;
      case PropertyId::kMinHeight:
        layout.min_height = value ? std::optional<float>(number) : std::nullopt;
        break;
      case PropertyId::kMaxWidth:
        layout.max_width = value ? std::optional<float>(number) : std::nullopt;
        break;
      case PropertyId::kMaxHeight:
        layout.max_height = value ? std::optional<float>(number) : std::nullopt;
        break;
      case PropertyId::kAspectRatio:
        layout.aspect_ratio = value ? std::optional<float>(number) : std::nullopt;
        break;
      case PropertyId::kFlexShrink:
        layout.flex_shrink = value ? number : defaults.layout.flex_shrink;
        break;
      default:
        ApplyLayoutProperty(id, number, &layout);
        break;
    }
  }
  return Status::Ok();
}
}  // namespace templatex
