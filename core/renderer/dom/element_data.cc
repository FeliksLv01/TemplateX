#include <algorithm>
#include <type_traits>

#include "core/renderer/dom/element.h"

namespace templatex {
namespace {
const ElementData& Defaults() {
  static const ElementData defaults;
  return defaults;
}

template <class Owner, class Field>
void AssignMember(ElementData& data, const std::optional<Value>& value, Field Owner::* member) {
  auto assign = [&](Field& field, const Field& fallback) {
    if (!value) {
      field = fallback;
    } else if constexpr (std::is_same_v<Field, ComponentString> ||
                         std::is_same_v<Field, std::string>) {
      field = *value->As<std::string>();
    } else if constexpr (NamedEnum<Field>) {
      field = ParseEnum<Field>(*value->As<std::string>()).value_or(fallback);
    } else if constexpr (std::is_same_v<Field, bool>) {
      field = *value->AsBool();
    } else if constexpr (std::is_same_v<Field, int>) {
      field = static_cast<int>(static_cast<float>(*value->AsNumber()));
    } else {
      field = *value->AsNumber();
    }
  };
  if constexpr (std::is_same_v<Owner, ElementData>) {
    assign(data.*member, Defaults().*member);
  } else if constexpr (std::is_same_v<Owner, ControlData>) {
    assign(data.MutableControls().*member, Defaults().Controls().*member);
  } else {
    assign(data.layout.*member, Defaults().layout.*member);
  }
}

struct PropertyBinding {
  PropertyId id;
  void (*apply)(ElementData&, const std::optional<Value>&);
};

template <auto Member>
constexpr PropertyBinding Bind(PropertyId id) {
  return {id, [](ElementData& data, const std::optional<Value>& value) {
            AssignMember(data, value, Member);
          }};
}

constexpr auto kAssignProperty = [] {
  constexpr PropertyBinding bindings[] = {
      Bind<&ElementData::text>(PropertyId::kText),
      Bind<&ElementData::url>(PropertyId::kUrl),
      Bind<&ElementData::url>(PropertyId::kSrc),
      Bind<&ElementData::description>(PropertyId::kDescription),
      Bind<&ElementData::fit>(PropertyId::kFit),
      Bind<&ElementData::placeholder>(PropertyId::kPlaceholder),
      Bind<&ElementData::background_color>(PropertyId::kBackgroundColor),
      Bind<&ElementData::color>(PropertyId::kColor),
      Bind<&ElementData::text_align>(PropertyId::kTextAlign),
      Bind<&ElementData::checked>(PropertyId::kChecked),
      Bind<&ElementData::indeterminate>(PropertyId::kIndeterminate),
      Bind<&ElementData::shape>(PropertyId::kShape),
      Bind<&ElementData::checked_color>(PropertyId::kCheckedColor),
      Bind<&ElementData::unchecked_border_color>(PropertyId::kUncheckedBorderColor),
      Bind<&ElementData::checkmark_color>(PropertyId::kCheckmarkColor),
      Bind<&ElementData::disabled_fill_color>(PropertyId::kDisabledFillColor),
      Bind<&ElementData::value>(PropertyId::kValue),
      Bind<&ElementData::read_only>(PropertyId::kReadOnly),
      Bind<&ElementData::disabled>(PropertyId::kDisabled),
      Bind<&ElementData::scroll_bar_enable>(PropertyId::kScrollBarEnable),
      Bind<&ElementData::overflow>(PropertyId::kOverflow),
      Bind<&ElementData::opacity>(PropertyId::kOpacity),
      Bind<&ElementData::font_size>(PropertyId::kFontSize),
      Bind<&ElementData::line_height>(PropertyId::kLineHeight),
      Bind<&ElementData::letter_spacing>(PropertyId::kLetterSpacing),
      Bind<&ElementData::font_weight>(PropertyId::kFontWeight),
      Bind<&ElementData::max_lines>(PropertyId::kMaxLines),
      Bind<&ControlData::min>(PropertyId::kMin),
      Bind<&ControlData::max>(PropertyId::kMax),
      Bind<&ControlData::value>(PropertyId::kSliderValue),
      Bind<&ControlData::divider_color>(PropertyId::kDividerColor),
      Bind<&ControlData::on_color>(PropertyId::kOnColor),
      Bind<&ControlData::off_color>(PropertyId::kOffColor),
      Bind<&ControlData::thumb_color>(PropertyId::kThumbColor),
      Bind<&ControlData::active_track_color>(PropertyId::kActiveTrackColor),
      Bind<&ControlData::inactive_track_color>(PropertyId::kInactiveTrackColor),
      Bind<&ControlData::step>(PropertyId::kStep),
      Bind<&ControlData::titles>(PropertyId::kTitles),
      Bind<&ControlData::indicator_color>(PropertyId::kIndicatorColor),
      Bind<&ControlData::active_text_color>(PropertyId::kActiveTextColor),
      Bind<&ControlData::inactive_text_color>(PropertyId::kInactiveTextColor),
      Bind<&LayoutStyle::min_width>(PropertyId::kMinWidth),
      Bind<&LayoutStyle::min_height>(PropertyId::kMinHeight),
      Bind<&LayoutStyle::max_width>(PropertyId::kMaxWidth),
      Bind<&LayoutStyle::max_height>(PropertyId::kMaxHeight),
      Bind<&LayoutStyle::aspect_ratio>(PropertyId::kAspectRatio),
      Bind<&LayoutStyle::flex_shrink>(PropertyId::kFlexShrink),
  };
  // PropertyId is an unsigned byte in the binary contract.
  std::array<decltype(PropertyBinding::apply), 256> table{};
  for (auto binding : bindings) {
    table[static_cast<size_t>(binding.id)] = binding.apply;
  }
  return table;
}();

Value SideValue(const std::optional<Value>& shorthand, const std::optional<Value>& side,
                size_t index, Value fallback) {
  if (side) {
    return *side;
  }
  if (!shorthand) {
    return fallback;
  }
  if (auto parts = shorthand->As<Value::Array>()) {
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
  auto& dimension = p.axis == Orientation::kVertical ? layout.width : layout.height;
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
    const auto keyword = ParseEnum<BorderLineStyle>(*style.As<std::string>());
    layout.border[i] = keyword == BorderLineStyle::kNone || keyword == BorderLineStyle::kHidden
                           ? 0.0f
                           : static_cast<float>(*width.As<double>());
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
  } else if constexpr (NamedEnum<T>) {
    return Value(std::string(EnumName(value)));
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
      field("orientation", &ElementData::orientation);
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
      visit("flexDirection", Value(std::string(EnumName(layout.flex_direction))));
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
  const auto internal = FindInternalProperty(domain, name);
  if (internal) {
    auto assign_handle = [&](ComponentString& handle, const char* error) {
      if (value && !value->Is<std::string>()) {
        return Status::InvalidArgument(error);
      }
      handle = value ? *value->As<std::string>() : "";
      return Status::Ok();
    };
    using enum InternalProperty;
    switch (*internal) {
      case kLongPressAction:
        return assign_handle(long_press_action, "invalid long press handle");
      case kListItems:
        if (type != ComponentType::kList) {
          break;
        }
        if (value && !value->Is<Value::Array>()) {
          return Status::InvalidArgument("invalid virtual list items");
        }
        list_items.Assign(value);
        return Status::Ok();

      case kVirtualList:
        if (type != ComponentType::kList) {
          break;
        }
        if (value && !value->Is<bool>()) {
          return Status::InvalidArgument("invalid virtual list marker");
        }
        virtual_list = value && *value->As<bool>();
        return Status::Ok();

      case kInputAction:
        if (type == ComponentType::kTextField) {
          return assign_handle(input_action, "invalid input event handle");
        }
        break;
      case kChangeAction:
        if (type == ComponentType::kCheckBox || type == ComponentType::kSlider ||
            type == ComponentType::kSwitch || type == ComponentType::kTabs) {
          return assign_handle(change_action, "invalid change event handle");
        }
        break;
      case kChangeEndAction:
        if (type == ComponentType::kSlider) {
          if (value && !value->Is<std::string>()) {
            return Status::InvalidArgument("invalid change event handle");
          }
          MutableControls().change_end_action = value ? *value->As<std::string>() : "";
          return Status::Ok();
        }
        break;
      case kLoadAction:
      case kErrorAction:
        if (type == ComponentType::kImage) {
          return assign_handle(*internal == kLoadAction ? load_action : error_action,
                               "invalid image event handle");
        }
        break;
      case kFlexDirection: {
        auto direction = std::optional(FlexDirection::kColumn);
        if (value) {
          auto text = value->AsString();
          direction = text ? ParseEnum<FlexDirection>(*text) : std::nullopt;
        }
        if (!direction) {
          return Status::InvalidArgument("invalid flex direction");
        }
        layout.flex_direction = *direction;
        return Status::Ok();
      }
    }
  }
  if (domain == PropertyDomain::kProps && type == ComponentType::kCustom) {
    if (value) {
      custom_props.Write().insert_or_assign(std::string(name), *value);
    } else {
      custom_props.Write().erase(std::string(name));
    }
    return Status::Ok();
  }
  const auto* property = FindProperty(type, domain, name);
  if (property && property->id == PropertyId::kOrientation &&
      (type == ComponentType::kList || type == ComponentType::kScroll)) {
    std::optional<Orientation> parsed = Orientation::kVertical;
    if (value) {
      const auto text = value->AsString();
      parsed = text ? ParseEnum<Orientation>(*text) : std::nullopt;
    }
    if (!parsed) {
      return Status::InvalidArgument("invalid list orientation");
    }
    orientation = *parsed;
    layout.flex_direction =
        orientation == Orientation::kHorizontal ? FlexDirection::kRow : FlexDirection::kColumn;
    return Status::Ok();
  }
  if (!property || property->id == PropertyId::kItems) {
    return Status::InvalidArgument("unsupported resolved property");
  }
  if (value) {
    std::string error;
    if (!ValidateProperty(*property, *value, &error)) {
      return Status::InvalidArgument(error);
    }
  }
  const auto id = property->id;
  const auto index = static_cast<size_t>(id);
  if (auto assign = kAssignProperty[index]) {
    assign(*this, value);
    return Status::Ok();
  }
  using enum PropertyId;
  switch (id) {
    case kAxis:
    case kDividerOrientation:
      AssignMember(*this, value, &ControlData::axis);
      ResolveDividerSize();
      break;
    case kThickness:
      AssignMember(*this, value, &ControlData::thickness);
      ResolveDividerSize();
      break;
    case kSpanCount:
      span_count = std::max(1, value ? static_cast<int>(*value->AsNumber()) : 1);
      break;
    case kSelectedIndex:
      MutableControls().selected_index =
          std::max(0, value ? static_cast<int>(*value->AsNumber()) : 0);
      break;
    case kTabBarHeight: {
      const double h = value ? *value->AsNumber() : 44;
      MutableControls().tab_bar_height = h > 0 ? h : 44;
      break;
    }
    case kSpans:
      RichSpans().Assign(value);
      break;
    case kMode: {
      if (!value) {
        fit = Defaults().fit;
        break;
      }
      switch (*ParseEnum<ImageMode>(*value->AsString())) {
        case ImageMode::kScaleToFill:
          fit = ImageFit::kFill;
          break;
        case ImageMode::kAspectFit:
          fit = ImageFit::kContain;
          break;
        case ImageMode::kAspectFill:
          fit = ImageFit::kCover;
          break;
        case ImageMode::kCenter:
          fit = ImageFit::kNone;
          break;
      }
      break;
    }
    case kDisplay:
      layout.display_none = value && value->AsString() == EnumName(DisplayMode::kNone);
      break;
    case kPosition:
      layout.absolute = value && value->AsString() == EnumName(PositionMode::kAbsolute);
      break;
    case kTop:
    case kRight:
    case kBottom:
    case kLeft: {
      const size_t side = index - static_cast<size_t>(kTop);
      layout.inset[side] = value ? value->AsNumber() : std::nullopt;
      break;
    }
    case kBorderTopLeftRadius:
    case kBorderTopRightRadius:
    case kBorderBottomRightRadius:
    case kBorderBottomLeftRadius: {
      const size_t side = index - static_cast<size_t>(kBorderTopLeftRadius);
      border.Write().corner_radius[side] = value;
      break;
    }
    case kBorder:
      border.Write().border_shorthand =
          value ? ParseBorderShorthand(*value->AsString()) : std::nullopt;
      RecalculateBorder();
      break;
    case kBorderTop:
    case kBorderRight:
    case kBorderBottom:
    case kBorderLeft: {
      const size_t side = index - static_cast<size_t>(kBorderTop);
      border.Write().side_border_shorthand[side] =
          value ? ParseBorderShorthand(*value->AsString()) : std::nullopt;
      RecalculateBorder();
      break;
    }
    case kBorderWidth:
      border.Write().border_width = value;
      RecalculateBorder();
      break;
    case kBorderTopWidth:
    case kBorderRightWidth:
    case kBorderBottomWidth:
    case kBorderLeftWidth: {
      const size_t side = index - static_cast<size_t>(kBorderTopWidth);
      border.Write().side_border_width[side] = value;
      RecalculateBorder();
      break;
    }
    case kBorderStyle:
      border.Write().border_style = value;
      RecalculateBorder();
      break;
    case kBorderTopStyle:
    case kBorderRightStyle:
    case kBorderBottomStyle:
    case kBorderLeftStyle: {
      const size_t side = index - static_cast<size_t>(kBorderTopStyle);
      border.Write().side_border_style[side] = value;
      RecalculateBorder();
      break;
    }
    case kBorderColor:
      border.Write().border_color = value;
      break;
    case kBorderTopColor:
    case kBorderRightColor:
    case kBorderBottomColor:
    case kBorderLeftColor: {
      const size_t side = index - static_cast<size_t>(kBorderTopColor);
      border.Write().side_border_color[side] = value;
      break;
    }
    case kBoxShadow:
      border.Write().box_shadow = value;
      break;
    case kBorderRadius:
      border.Write().border_radius = value;
      break;
    case kWidth:
    case kHeight: {
      LayoutStyle explicit_style;
      if (value) {
        ApplyDimensionProperty(id, *value, &explicit_style);
      }
      auto dimension = id == kWidth ? explicit_style.width : explicit_style.height;
      if (type == ComponentType::kDivider) {
        auto& controls = MutableControls();
        (id == kWidth ? controls.width : controls.height) = dimension;
        ResolveDividerSize();
      } else {
        if (!value && type == ComponentType::kCheckBox) {
          dimension = 20;
        }
        (id == kWidth ? layout.width : layout.height) = dimension;
      }
      break;
    }
    default:
      ApplyLayoutProperty(id, value ? static_cast<float>(*value->AsNumber()) : 0, &layout);
      break;
  }
  return Status::Ok();
}
}  // namespace templatex
