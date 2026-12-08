#include "core/renderer/dom/element.h"

namespace templatex {
namespace {
Value SideValue(const std::optional<Value>& shorthand, const std::optional<Value>& side,
                size_t index, Value fallback) {
  if (side) {
    return *side;
  }
  if (!shorthand) {
    return fallback;
  }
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

void ElementData::ResolveDividerSize() {
  const auto& p = Controls();
  layout.width = p.width;
  layout.height = p.height;
  auto& dimension = p.axis == "vertical" ? layout.width : layout.height;
  if (!dimension) {
    dimension = p.thickness;
  }
}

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
  if (!border.HasValue()) {
    return {};
  }
  const auto& appearance = border.Get();
  Value::Object values;
  if (appearance.border_radius) {
    values.emplace("borderRadius", *appearance.border_radius);
  }
  constexpr const char* kCornerNames[] = {"borderTopLeftRadius", "borderTopRightRadius",
                                          "borderBottomRightRadius", "borderBottomLeftRadius"};
  for (size_t i = 0; i < appearance.corner_radius.size(); ++i) {
    if (appearance.corner_radius[i]) {
      values.emplace(kCornerNames[i], *appearance.corner_radius[i]);
    }
  }
  auto base = [&](const char* name, const std::optional<Value>& explicit_value,
                  const Value& shorthand_value) {
    if (explicit_value) {
      values.emplace(name, *explicit_value);
    } else if (appearance.border_shorthand) {
      values.emplace(name, shorthand_value);
    }
  };
  base("borderWidth", appearance.border_width,
       Value(appearance.border_shorthand ? appearance.border_shorthand->width : 0.0));
  base("borderColor", appearance.border_color,
       Value(appearance.border_shorthand ? appearance.border_shorthand->color : ""));
  base("borderStyle", appearance.border_style,
       Value(appearance.border_shorthand ? appearance.border_shorthand->style : ""));
  constexpr const char* kWidthNames[] = {"borderTopWidth", "borderRightWidth", "borderBottomWidth",
                                         "borderLeftWidth"};
  constexpr const char* kColorNames[] = {"borderTopColor", "borderRightColor", "borderBottomColor",
                                         "borderLeftColor"};
  constexpr const char* kStyleNames[] = {"borderTopStyle", "borderRightStyle", "borderBottomStyle",
                                         "borderLeftStyle"};
  for (size_t i = 0; i < 4; ++i) {
    const auto& declaration = appearance.side_border_shorthand[i];
    if (appearance.side_border_width[i]) {
      values.emplace(kWidthNames[i], *appearance.side_border_width[i]);
    } else if (declaration) {
      values.emplace(kWidthNames[i], Value(declaration->width));
    }
    if (appearance.side_border_color[i]) {
      values.emplace(kColorNames[i], *appearance.side_border_color[i]);
    } else if (declaration) {
      values.emplace(kColorNames[i], Value(declaration->color));
    }
    if (appearance.side_border_style[i]) {
      values.emplace(kStyleNames[i], *appearance.side_border_style[i]);
    } else if (declaration) {
      values.emplace(kStyleNames[i], Value(declaration->style));
    }
  }
  return values;
}

namespace {
template <class T>
Value PropertyValue(const T& value) {
  if constexpr (std::is_same_v<T, Value> || std::is_same_v<T, bool>) {
    return Value(value);
  } else if constexpr (std::is_arithmetic_v<T>) {
    return Value(double(value));
  } else {
    return Value(std::string(value));
  }
}
}  // namespace

void ElementData::VisitPropertyChanges(PropertyDomain domain, const ElementData* old,
                                       const PropertyVisitor& visit) const {
  auto changed = [&](std::string_view name, const auto& value, bool present, bool was_present,
                     bool equal) {
    if (present && (!was_present || !equal)) {
      visit(name, PropertyValue(value));
    } else if (!present && was_present) {
      visit(name, std::nullopt);
    }
  };
  auto field = [&](std::string_view name, auto member, bool present = true,
                   bool was_present = true) {
    const auto& value = this->*member;
    changed(name, value, present, old && was_present, old && value == old->*member);
  };
  auto optional_text = [&](std::string_view name, auto member) {
    field(name, member, !(this->*member).empty(), old && !(old->*member).empty());
  };
  auto diff_object = [&](const Value::Object& next, const Value::Object* prior) {
    for (const auto& [name, value] : next) {
      if (prior) {
        auto it = prior->find(name);
        if (it != prior->end() && it->second == value) {
          continue;
        }
      }
      visit(name, value);
    }
    if (prior) {
      for (const auto& [name, value] : *prior) {
        if (!next.contains(name)) {
          visit(name, std::nullopt);
        }
      }
    }
  };
  if (domain == PropertyDomain::kProps) {
    optional_text("longPressAction", &ElementData::long_press_action);
    if (type == ComponentType::kCustom) {
      if (!old || old->custom_props != custom_props) {
        diff_object(custom_props.Get(), old ? &old->custom_props.Get() : nullptr);
      }
      return;
    }
    if (type == ComponentType::kRichText) {
      changed("spans", RichSpans().Snapshot(), true, old, old && old->RichSpans() == RichSpans());
    }
    if (type == ComponentType::kList) {
      field("virtualList", &ElementData::virtual_list, virtual_list, old && old->virtual_list);
      field("spanCount", &ElementData::span_count);
      changed("listItems", list_items.Snapshot(), virtual_list, old && old->virtual_list,
              old && old->list_items == list_items);
    }
    if (type == ComponentType::kList || type == ComponentType::kScroll) {
      field("orientation", &ElementData::list_orientation);
      field("scrollBarEnable", &ElementData::scroll_bar_enable);
    }
    if (type == ComponentType::kButton || type == ComponentType::kText) {
      field("text", &ElementData::text);
    }
    auto control_field = [&](std::string_view name, auto member) {
      changed(name, Controls().*member, true, old,
              old && Controls().*member == old->Controls().*member);
    };
    if (type == ComponentType::kDivider) {
      control_field("axis", &ControlData::axis);
      control_field("thickness", &ControlData::thickness);
      control_field("color", &ControlData::divider_color);
    }
    if (type == ComponentType::kTabs) {
      optional_text("changeAction", &ElementData::change_action);
      control_field("selectedIndex", &ControlData::selected_index);
      control_field("titles", &ControlData::titles);
      control_field("tabBarHeight", &ControlData::tab_bar_height);
    }
    if (type == ComponentType::kSlider || type == ComponentType::kSwitch) {
      optional_text("changeAction", &ElementData::change_action);
      field("description", &ElementData::description);
      if (type == ComponentType::kSwitch) {
        field("checked", &ElementData::checked);
      } else {
        control_field("value", &ControlData::value);
        control_field("min", &ControlData::min);
        control_field("max", &ControlData::max);
        const auto& p = Controls();
        changed("step", p.step.value_or(0), p.step.has_value(),
                old && old->Controls().step.has_value(), old && old->Controls().step == p.step);
        changed("changeEndAction", p.change_end_action, !p.change_end_action.empty(),
                old && !old->Controls().change_end_action.empty(),
                old && p.change_end_action == old->Controls().change_end_action);
      }
    }
    if (type == ComponentType::kSlider || type == ComponentType::kSwitch ||
        type == ComponentType::kButton || type == ComponentType::kCheckBox ||
        type == ComponentType::kTextField) {
      field("disabled", &ElementData::disabled);
    }
    if (type == ComponentType::kCheckBox) {
      field("checked", &ElementData::checked);
      field("indeterminate", &ElementData::indeterminate);
      field("shape", &ElementData::shape);
      field("description", &ElementData::description);
      optional_text("changeAction", &ElementData::change_action);
    }
    if (type == ComponentType::kTextField) {
      field("value", &ElementData::value);
      field("placeholder", &ElementData::placeholder);
      field("readOnly", &ElementData::read_only);
      optional_text("inputAction", &ElementData::input_action);
    }
    if (type == ComponentType::kImage) {
      field("url", &ElementData::url);
      field("description", &ElementData::description);
      field("fit", &ElementData::fit);
      optional_text("placeholder", &ElementData::placeholder);
      optional_text("loadAction", &ElementData::load_action);
      optional_text("errorAction", &ElementData::error_action);
    }
    return;
  }
  if (!old || old->layout != layout) {
    auto dimension = [&](std::string_view name, std::optional<float> value,
                         std::optional<float> prior) {
      changed(name, value.value_or(0), value.has_value(), prior.has_value(), value == prior);
    };
    auto length = [&](std::string_view name, auto member) {
      dimension(name, layout.*member, old ? old->layout.*member : std::nullopt);
    };
    length("width", &LayoutStyle::width);
    length("height", &LayoutStyle::height);
    length("minWidth", &LayoutStyle::min_width);
    length("minHeight", &LayoutStyle::min_height);
    length("maxWidth", &LayoutStyle::max_width);
    length("maxHeight", &LayoutStyle::max_height);
    length("aspectRatio", &LayoutStyle::aspect_ratio);

    constexpr const char* kInsets[] = {"top", "right", "bottom", "left"};
    for (size_t i = 0; i < 4; ++i) {
      dimension(kInsets[i], layout.inset[i], old ? old->layout.inset[i] : std::nullopt);
    }
    auto scalar = [&](std::string_view name, auto member) {
      changed(name, layout.*member, true, old, old && layout.*member == old->layout.*member);
    };
    scalar("padding", &LayoutStyle::padding);
    scalar("gap", &LayoutStyle::gap);
    scalar("flexGrow", &LayoutStyle::flex_grow);
    scalar("flexShrink", &LayoutStyle::flex_shrink);
    if (!old || old->layout.flex_direction != layout.flex_direction) {
      visit("flexDirection",
            Value(std::string(layout.flex_direction == FlexDirection::kRow ? "row" : "column")));
    }
    if (!old || old->layout.display_none != layout.display_none) {
      visit("display", Value(std::string(layout.display_none ? "none" : "flex")));
    }
    if (!old || old->layout.absolute != layout.absolute) {
      visit("position", Value(std::string(layout.absolute ? "absolute" : "relative")));
    }
  }
  if (old ? old->border != border : border.HasValue()) {
    const auto& shadow = border.Get().box_shadow;
    if (old ? old->border.Get().box_shadow != shadow : shadow.has_value()) {
      visit("boxShadow", shadow);
    }
    const auto prior = old ? old->BorderStyles() : Value::Object{};
    diff_object(BorderStyles(), &prior);
  }
  field("overflow", &ElementData::overflow);
  field("opacity", &ElementData::opacity);
  if (type == ComponentType::kSlider || type == ComponentType::kSwitch) {
    auto tint = [&](std::string_view name, auto member) {
      const auto& current = Controls().*member;
      changed(name, current, !current.empty(), old && !(old->Controls().*member).empty(),
              old && current == old->Controls().*member);
    };
    tint("thumbColor", &ControlData::thumb_color);
    if (type == ComponentType::kSwitch) {
      tint("onColor", &ControlData::on_color);
      tint("offColor", &ControlData::off_color);
    } else {
      tint("activeTrackColor", &ControlData::active_track_color);
      tint("inactiveTrackColor", &ControlData::inactive_track_color);
    }
  }
  if (type == ComponentType::kTabs) {
    auto tab_color = [&](std::string_view name, auto member) {
      const auto& current = Controls().*member;
      changed(name, current, !current.empty(), old && !(old->Controls().*member).empty(),
              old && current == old->Controls().*member);
    };
    tab_color("indicatorColor", &ControlData::indicator_color);
    tab_color("activeTextColor", &ControlData::active_text_color);
    tab_color("inactiveTextColor", &ControlData::inactive_text_color);
  }
  optional_text("backgroundColor", &ElementData::background_color);
  optional_text("color", &ElementData::color);
  if (type == ComponentType::kCheckBox) {
    field("checkedColor", &ElementData::checked_color);
    field("uncheckedBorderColor", &ElementData::unchecked_border_color);
    field("checkmarkColor", &ElementData::checkmark_color);
    field("disabledFillColor", &ElementData::disabled_fill_color);
  }
  if (type == ComponentType::kRichText || type == ComponentType::kText ||
      type == ComponentType::kButton || type == ComponentType::kTextField) {
    field("fontSize", &ElementData::font_size);
    field("fontWeight", &ElementData::font_weight);
    if (type != ComponentType::kTextField) {
      field("maxLines", &ElementData::max_lines);
    }
  }
  if (type == ComponentType::kRichText || type == ComponentType::kText ||
      type == ComponentType::kTextField) {
    field("textAlign", &ElementData::text_align);
    if (type == ComponentType::kRichText || type == ComponentType::kText) {
      field("lineHeight", &ElementData::line_height);
    }
    field("letterSpacing", &ElementData::letter_spacing);
  }
}

namespace {
Value::Object Snapshot(const ElementData& data, PropertyDomain domain) {
  Value::Object values;
  data.VisitPropertyChanges(domain, nullptr,
                            [&](std::string_view name, std::optional<Value> value) {
                              values.emplace(name, std::move(*value));
                            });
  return values;
}
}  // namespace

Value::Object ElementData::Props() const { return Snapshot(*this, PropertyDomain::kProps); }

Value::Object ElementData::Style() const { return Snapshot(*this, PropertyDomain::kStyle); }

Status ElementData::ApplyProperty(PropertyDomain domain, std::string_view name,
                                  const std::optional<Value>& value) {
  if (domain == PropertyDomain::kProps && name == "longPressAction" &&
      (type != ComponentType::kCustom || IsCatalogPlatformComponent(custom_type))) {
    if (value && !std::get_if<std::string>(&value->storage())) {
      return Status::InvalidArgument("invalid long press handle");
    }
    long_press_action = value ? std::get<std::string>(value->storage()) : "";
    return Status::Ok();
  }
  if (domain == PropertyDomain::kProps && type == ComponentType::kList && name == "listItems") {
    if (value && !std::get_if<Value::Array>(&value->storage())) {
      return Status::InvalidArgument("invalid virtual list items");
    }
    list_items.Assign(value);
    return Status::Ok();
  }
  if (domain == PropertyDomain::kProps && type == ComponentType::kList && name == "virtualList") {
    if (value && !std::get_if<bool>(&value->storage())) {
      return Status::InvalidArgument("invalid virtual list marker");
    }
    virtual_list = value && std::get<bool>(value->storage());
    return Status::Ok();
  }
  if (domain == PropertyDomain::kProps &&
      (type == ComponentType::kList || type == ComponentType::kScroll) && name == "orientation") {
    if (value && (!std::get_if<std::string>(&value->storage()) ||
                  (std::get<std::string>(value->storage()) != "vertical" &&
                   std::get<std::string>(value->storage()) != "horizontal"))) {
      return Status::InvalidArgument("invalid list orientation");
    }
    list_orientation = value ? std::get<std::string>(value->storage()) : "vertical";
    layout.flex_direction =
        list_orientation == "horizontal" ? FlexDirection::kRow : FlexDirection::kColumn;
    return Status::Ok();
  }
  if (domain == PropertyDomain::kProps && type == ComponentType::kTextField &&
      name == "inputAction") {
    if (value && !std::get_if<std::string>(&value->storage())) {
      return Status::InvalidArgument("invalid input event handle");
    }
    input_action = value ? std::get<std::string>(value->storage()) : "";
    return Status::Ok();
  }
  if (domain == PropertyDomain::kProps &&
      (type == ComponentType::kCheckBox || type == ComponentType::kSlider ||
       type == ComponentType::kSwitch || type == ComponentType::kTabs) &&
      (name == "changeAction" || (type == ComponentType::kSlider && name == "changeEndAction"))) {
    if (value && !std::get_if<std::string>(&value->storage())) {
      return Status::InvalidArgument("invalid change event handle");
    }
    if (name == "changeEndAction") {
      MutableControls().change_end_action = value ? std::get<std::string>(value->storage()) : "";
    } else {
      change_action = value ? std::get<std::string>(value->storage()) : "";
    }
    return Status::Ok();
  }
  // Opaque event handles are emitted by the instance runtime, never accepted
  // from template props. They travel through the existing property mutation.
  if (domain == PropertyDomain::kProps && type == ComponentType::kImage &&
      (name == "loadAction" || name == "errorAction")) {
    if (value && !std::get_if<std::string>(&value->storage())) {
      return Status::InvalidArgument("invalid image event handle");
    }
    auto& handle = name == "loadAction" ? load_action : error_action;
    handle = value ? std::get<std::string>(value->storage()) : "";
    return Status::Ok();
  }
  if (domain == PropertyDomain::kProps && type == ComponentType::kCustom) {
    if (value) {
      custom_props.Write().insert_or_assign(std::string(name), *value);
    } else {
      custom_props.Write().erase(std::string(name));
    }
    return Status::Ok();
  }
  // This is an internal resolved style, not a new public DSL property.
  if (domain == PropertyDomain::kStyle && name == "flexDirection") {
    if (!value) {
      layout.flex_direction = FlexDirection::kColumn;
      return Status::Ok();
    }
    auto text = std::get_if<std::string>(&value->storage());
    if (!text || (*text != "row" && *text != "column")) {
      return Status::InvalidArgument("invalid flex direction");
    }
    layout.flex_direction = *text == "row" ? FlexDirection::kRow : FlexDirection::kColumn;
    return Status::Ok();
  }
  const auto* property = FindProperty(type, domain, name);
  if (!property || property->id == PropertyId::kItems) {
    return Status::InvalidArgument("unsupported resolved property");
  }
  if (value) {
    std::string error;
    if (!ValidateProperty(*property, *value, &error)) {
      return Status::InvalidArgument(error);
    }
  }
  const ElementData defaults;
  const auto id = property->id;
  switch (id) {
    case PropertyId::kAxis:
    case PropertyId::kDividerOrientation:
      MutableControls().axis = value ? std::get<std::string>(value->storage()) : "horizontal";
      ResolveDividerSize();
      return Status::Ok();
    case PropertyId::kThickness:
      MutableControls().thickness = value ? std::get<double>(value->storage()) : 1;
      ResolveDividerSize();
      return Status::Ok();
    case PropertyId::kStep:
      MutableControls().step =
          value ? std::optional(std::get<double>(value->storage())) : std::nullopt;
      return Status::Ok();
    case PropertyId::kSliderValue:
      MutableControls().value = value ? std::get<double>(value->storage()) : 0;
      return Status::Ok();
    case PropertyId::kMin:
      MutableControls().min = value ? std::get<double>(value->storage()) : 0;
      return Status::Ok();
    case PropertyId::kMax:
      MutableControls().max = value ? std::get<double>(value->storage()) : 100;
      return Status::Ok();
    case PropertyId::kDividerColor:
      MutableControls().divider_color = value ? std::get<std::string>(value->storage()) : "#E5E5E5";
      return Status::Ok();
    case PropertyId::kOnColor:
      MutableControls().on_color = value ? std::get<std::string>(value->storage()) : "";
      return Status::Ok();
    case PropertyId::kOffColor:
      MutableControls().off_color = value ? std::get<std::string>(value->storage()) : "";
      return Status::Ok();
    case PropertyId::kThumbColor:
      MutableControls().thumb_color = value ? std::get<std::string>(value->storage()) : "";
      return Status::Ok();
    case PropertyId::kActiveTrackColor:
      MutableControls().active_track_color = value ? std::get<std::string>(value->storage()) : "";
      return Status::Ok();
    case PropertyId::kInactiveTrackColor:
      MutableControls().inactive_track_color = value ? std::get<std::string>(value->storage()) : "";
      return Status::Ok();
    case PropertyId::kSpanCount: {
      const int next = value ? static_cast<int>(std::get<double>(value->storage())) : 1;
      span_count = next < 1 ? 1 : next;
      return Status::Ok();
    }
    case PropertyId::kSelectedIndex: {
      const int next = value ? static_cast<int>(std::get<double>(value->storage())) : 0;
      MutableControls().selected_index = next < 0 ? 0 : next;
      return Status::Ok();
    }
    case PropertyId::kTitles:
      MutableControls().titles = value ? std::get<std::string>(value->storage()) : "";
      return Status::Ok();
    case PropertyId::kTabBarHeight: {
      const double h = value ? std::get<double>(value->storage()) : 44.0;
      MutableControls().tab_bar_height = h > 0 ? h : 44.0;
      return Status::Ok();
    }
    case PropertyId::kIndicatorColor:
      MutableControls().indicator_color =
          value ? std::get<std::string>(value->storage()) : "#FF2442";
      return Status::Ok();
    case PropertyId::kActiveTextColor:
      MutableControls().active_text_color =
          value ? std::get<std::string>(value->storage()) : "#1F2329";
      return Status::Ok();
    case PropertyId::kInactiveTextColor:
      MutableControls().inactive_text_color =
          value ? std::get<std::string>(value->storage()) : "#8F959E";
      return Status::Ok();
    default:
      break;
  }
  if (id == PropertyId::kScrollBarEnable) {
    scroll_bar_enable = value ? std::get<bool>(value->storage()) : defaults.scroll_bar_enable;
  } else if (id == PropertyId::kSpans) {
    RichSpans().Assign(value);
  } else if (id == PropertyId::kText) {
    text = value ? std::get<std::string>(value->storage()) : defaults.text;
  } else if (id == PropertyId::kUrl || id == PropertyId::kSrc) {
    url = value ? std::get<std::string>(value->storage()) : defaults.url;
  } else if (id == PropertyId::kDescription) {
    description = value ? std::get<std::string>(value->storage()) : defaults.description;
  } else if (id == PropertyId::kFit) {
    fit = value ? std::get<std::string>(value->storage()) : defaults.fit;
  } else if (id == PropertyId::kMode) {
    if (!value) {
      fit = defaults.fit;
    } else {
      const auto& mode = std::get<std::string>(value->storage());
      fit = mode == "aspectFit"    ? "contain"
            : mode == "aspectFill" ? "cover"
            : mode == "center"     ? "none"
                                   : "fill";
    }
  } else if (id == PropertyId::kPlaceholder) {
    placeholder = value ? std::get<std::string>(value->storage()) : defaults.placeholder;
  } else if (id == PropertyId::kBackgroundColor) {
    background_color = value ? std::get<std::string>(value->storage()) : defaults.background_color;
  } else if (id == PropertyId::kDisplay) {
    layout.display_none = value && std::get<std::string>(value->storage()) == "none";
  } else if (id == PropertyId::kPosition) {
    layout.absolute = value && std::get<std::string>(value->storage()) == "absolute";
  } else if (property->type == PropertyValueType::kOffset) {
    const size_t side = id == PropertyId::kTop      ? 0
                        : id == PropertyId::kRight  ? 1
                        : id == PropertyId::kBottom ? 2
                                                    : 3;
    layout.inset[side] =
        value ? std::optional<float>(std::get<double>(value->storage())) : std::nullopt;
  } else if (id == PropertyId::kOpacity) {
    opacity = value ? std::get<double>(value->storage()) : defaults.opacity;
  } else if (id == PropertyId::kOverflow) {
    overflow = value ? std::get<std::string>(value->storage()) : defaults.overflow;
  } else if (id == PropertyId::kBoxShadow) {
    border.Write().box_shadow = value;
  } else if (id == PropertyId::kBorderRadius) {
    border.Write().border_radius = value;
  } else if (id == PropertyId::kBorderTopLeftRadius) {
    border.Write().corner_radius[0] = value;
  } else if (id == PropertyId::kBorderTopRightRadius) {
    border.Write().corner_radius[1] = value;
  } else if (id == PropertyId::kBorderBottomRightRadius) {
    border.Write().corner_radius[2] = value;
  } else if (id == PropertyId::kBorderBottomLeftRadius) {
    border.Write().corner_radius[3] = value;
  } else if (id == PropertyId::kBorderWidth) {
    border.Write().border_width = value;
    RecalculateBorder();
  } else if (id == PropertyId::kBorderColor) {
    border.Write().border_color = value;
  } else if (id == PropertyId::kBorderStyle) {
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
  } else if (id == PropertyId::kColor) {
    color = value ? std::get<std::string>(value->storage()) : defaults.color;
  } else if (id == PropertyId::kTextAlign) {
    text_align = value ? std::get<std::string>(value->storage()) : defaults.text_align;
  } else if (id == PropertyId::kChecked) {
    checked = value ? std::get<bool>(value->storage()) : defaults.checked;
  } else if (id == PropertyId::kIndeterminate) {
    indeterminate = value ? std::get<bool>(value->storage()) : defaults.indeterminate;
  } else if (id == PropertyId::kShape) {
    shape = value ? std::get<std::string>(value->storage()) : defaults.shape;
  } else if (id == PropertyId::kCheckedColor) {
    checked_color = value ? std::get<std::string>(value->storage()) : defaults.checked_color;
  } else if (id == PropertyId::kUncheckedBorderColor) {
    unchecked_border_color =
        value ? std::get<std::string>(value->storage()) : defaults.unchecked_border_color;
  } else if (id == PropertyId::kCheckmarkColor) {
    checkmark_color = value ? std::get<std::string>(value->storage()) : defaults.checkmark_color;
  } else if (id == PropertyId::kDisabledFillColor) {
    disabled_fill_color =
        value ? std::get<std::string>(value->storage()) : defaults.disabled_fill_color;
  } else if (id == PropertyId::kValue) {
    this->value = value ? std::get<std::string>(value->storage()) : defaults.value;
  } else if (id == PropertyId::kReadOnly) {
    read_only = value ? std::get<bool>(value->storage()) : defaults.read_only;
  } else if (id == PropertyId::kDisabled) {
    disabled = value ? std::get<bool>(value->storage()) : defaults.disabled;
  } else if (property->type == PropertyValueType::kDimension) {
    if (type == ComponentType::kDivider) {
      LayoutStyle explicit_style;
      if (value) {
        ApplyDimensionProperty(id, *value, &explicit_style);
      }
      if (id == PropertyId::kWidth) {
        MutableControls().width = explicit_style.width;
      } else {
        MutableControls().height = explicit_style.height;
      }
      ResolveDividerSize();
      return Status::Ok();
    }
    if (value) {
      ApplyDimensionProperty(id, *value, &layout);
    } else if (id == PropertyId::kWidth) {
      layout.width = type == ComponentType::kCheckBox ? std::optional<float>(20) : std::nullopt;
    } else {
      layout.height = type == ComponentType::kCheckBox ? std::optional<float>(20) : std::nullopt;
    }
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
