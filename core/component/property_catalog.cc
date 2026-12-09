#include "core/component/property_catalog.h"

#include <algorithm>
#include <array>
#include <clocale>
#include <cmath>
#include <compare>
#include <cstdlib>
#include <locale>

#include "core/base/parse_utils.h"

namespace templatex {
namespace {
#include "core/component/generated_components.inc"
#include "core/component/generated_platform_components.inc"
constexpr std::array kProperties = {
    PropertyDefinition{PropertyId::kDisplay, "display", PropertyDomain::kStyle,
                       PropertyValueType::kDisplay, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kPosition, "position", PropertyDomain::kStyle,
                       PropertyValueType::kPosition, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kTop, "top", PropertyDomain::kStyle, PropertyValueType::kOffset,
                       UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kRight, "right", PropertyDomain::kStyle,
                       PropertyValueType::kOffset, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBottom, "bottom", PropertyDomain::kStyle,
                       PropertyValueType::kOffset, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kLeft, "left", PropertyDomain::kStyle,
                       PropertyValueType::kOffset, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kOpacity, "opacity", PropertyDomain::kStyle,
                       PropertyValueType::kOpacity, UpdateScope::kPaint},

    PropertyDefinition{PropertyId::kSliderValue, "value", PropertyDomain::kProps,
                       PropertyValueType::kNumber, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kMin, "min", PropertyDomain::kProps, PropertyValueType::kNumber,
                       UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kMax, "max", PropertyDomain::kProps, PropertyValueType::kNumber,
                       UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kStep, "step", PropertyDomain::kProps,
                       PropertyValueType::kNumber, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kAxis, "axis", PropertyDomain::kProps,
                       PropertyValueType::kString, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kDividerOrientation, "orientation", PropertyDomain::kProps,
                       PropertyValueType::kString, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kThickness, "thickness", PropertyDomain::kProps,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kDividerColor, "color", PropertyDomain::kProps,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kOnColor, "onColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kOffColor, "offColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kThumbColor, "thumbColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kActiveTrackColor, "activeTrackColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kInactiveTrackColor, "inactiveTrackColor",
                       PropertyDomain::kStyle, PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kChecked, "checked", PropertyDomain::kProps,
                       PropertyValueType::kBoolean, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kIndeterminate, "indeterminate", PropertyDomain::kProps,
                       PropertyValueType::kBoolean, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kShape, "shape", PropertyDomain::kProps,
                       PropertyValueType::kString, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kCheckedColor, "checkedColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kUncheckedBorderColor, "uncheckedBorderColor",
                       PropertyDomain::kStyle, PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kCheckmarkColor, "checkmarkColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kDisabledFillColor, "disabledFillColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kValue, "value", PropertyDomain::kProps,
                       PropertyValueType::kString, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kReadOnly, "readOnly", PropertyDomain::kProps,
                       PropertyValueType::kBoolean, UpdateScope::kEvent},
    PropertyDefinition{PropertyId::kSpans, "spans", PropertyDomain::kProps,
                       PropertyValueType::kArray, UpdateScope::kMeasure},
    PropertyDefinition{PropertyId::kText, "text", PropertyDomain::kProps,
                       PropertyValueType::kString, UpdateScope::kMeasure},
    PropertyDefinition{PropertyId::kDisabled, "disabled", PropertyDomain::kProps,
                       PropertyValueType::kBoolean, UpdateScope::kEvent},
    PropertyDefinition{PropertyId::kItems, "items", PropertyDomain::kProps,
                       PropertyValueType::kArray, UpdateScope::kStructure},
    PropertyDefinition{PropertyId::kScrollBarEnable, "scrollBarEnable", PropertyDomain::kProps,
                       PropertyValueType::kBoolean, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kOrientation, "orientation", PropertyDomain::kProps,
                       PropertyValueType::kString, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kSpanCount, "spanCount", PropertyDomain::kProps,
                       PropertyValueType::kNumber, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kSelectedIndex, "selectedIndex", PropertyDomain::kProps,
                       PropertyValueType::kNumber, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kTitles, "titles", PropertyDomain::kProps,
                       PropertyValueType::kString, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kTabBarHeight, "tabBarHeight", PropertyDomain::kProps,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kIndicatorColor, "indicatorColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kActiveTextColor, "activeTextColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kInactiveTextColor, "inactiveTextColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kUrl, "url", PropertyDomain::kProps, PropertyValueType::kString,
                       UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kDescription, "description", PropertyDomain::kProps,
                       PropertyValueType::kString, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kFit, "fit", PropertyDomain::kProps,
                       PropertyValueType::kImageFit, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kSrc, "src", PropertyDomain::kProps, PropertyValueType::kString,
                       UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kMode, "mode", PropertyDomain::kProps,
                       PropertyValueType::kImageMode, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kPlaceholder, "placeholder", PropertyDomain::kProps,
                       PropertyValueType::kString, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kHeight, "height", PropertyDomain::kStyle,
                       PropertyValueType::kDimension, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kWidth, "width", PropertyDomain::kStyle,
                       PropertyValueType::kDimension, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kMinHeight, "minHeight", PropertyDomain::kStyle,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kMinWidth, "minWidth", PropertyDomain::kStyle,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kMaxHeight, "maxHeight", PropertyDomain::kStyle,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kMaxWidth, "maxWidth", PropertyDomain::kStyle,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kGap, "gap", PropertyDomain::kStyle, PropertyValueType::kLength,
                       UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kPadding, "padding", PropertyDomain::kStyle,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kFlexGrow, "flexGrow", PropertyDomain::kStyle,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kFlexShrink, "flexShrink", PropertyDomain::kStyle,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kFontSize, "fontSize", PropertyDomain::kStyle,
                       PropertyValueType::kFontSize, UpdateScope::kMeasure},
    PropertyDefinition{PropertyId::kFontWeight, "fontWeight", PropertyDomain::kStyle,
                       PropertyValueType::kFontWeight, UpdateScope::kMeasure},
    PropertyDefinition{PropertyId::kMaxLines, "maxLines", PropertyDomain::kStyle,
                       PropertyValueType::kMaxLines, UpdateScope::kMeasure},
    PropertyDefinition{PropertyId::kAspectRatio, "aspectRatio", PropertyDomain::kStyle,
                       PropertyValueType::kAspectRatio, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBackgroundColor, "backgroundColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kColor, "color", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kTextAlign, "textAlign", PropertyDomain::kStyle,
                       PropertyValueType::kTextAlign, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kLineHeight, "lineHeight", PropertyDomain::kStyle,
                       PropertyValueType::kLineHeight, UpdateScope::kMeasure},
    PropertyDefinition{PropertyId::kLetterSpacing, "letterSpacing", PropertyDomain::kStyle,
                       PropertyValueType::kLetterSpacing, UpdateScope::kMeasure},
    PropertyDefinition{PropertyId::kBorderRadius, "borderRadius", PropertyDomain::kStyle,
                       PropertyValueType::kRadiusShorthand, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kBorderTopLeftRadius, "borderTopLeftRadius",
                       PropertyDomain::kStyle, PropertyValueType::kCornerRadius,
                       UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kBorderTopRightRadius, "borderTopRightRadius",
                       PropertyDomain::kStyle, PropertyValueType::kCornerRadius,
                       UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kBorderBottomRightRadius, "borderBottomRightRadius",
                       PropertyDomain::kStyle, PropertyValueType::kCornerRadius,
                       UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kBorderBottomLeftRadius, "borderBottomLeftRadius",
                       PropertyDomain::kStyle, PropertyValueType::kCornerRadius,
                       UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kBorderWidth, "borderWidth", PropertyDomain::kStyle,
                       PropertyValueType::kBorderWidths, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderTopWidth, "borderTopWidth", PropertyDomain::kStyle,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderRightWidth, "borderRightWidth", PropertyDomain::kStyle,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderBottomWidth, "borderBottomWidth", PropertyDomain::kStyle,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderLeftWidth, "borderLeftWidth", PropertyDomain::kStyle,
                       PropertyValueType::kLength, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderColor, "borderColor", PropertyDomain::kStyle,
                       PropertyValueType::kBorderColors, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kBorderTopColor, "borderTopColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kBorderRightColor, "borderRightColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kBorderBottomColor, "borderBottomColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kBorderLeftColor, "borderLeftColor", PropertyDomain::kStyle,
                       PropertyValueType::kColor, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kBorderStyle, "borderStyle", PropertyDomain::kStyle,
                       PropertyValueType::kBorderStyles, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderTopStyle, "borderTopStyle", PropertyDomain::kStyle,
                       PropertyValueType::kBorderStyle, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderRightStyle, "borderRightStyle", PropertyDomain::kStyle,
                       PropertyValueType::kBorderStyle, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderBottomStyle, "borderBottomStyle", PropertyDomain::kStyle,
                       PropertyValueType::kBorderStyle, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderLeftStyle, "borderLeftStyle", PropertyDomain::kStyle,
                       PropertyValueType::kBorderStyle, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorder, "border", PropertyDomain::kStyle,
                       PropertyValueType::kBorderShorthand, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderTop, "borderTop", PropertyDomain::kStyle,
                       PropertyValueType::kBorderShorthand, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderRight, "borderRight", PropertyDomain::kStyle,
                       PropertyValueType::kBorderShorthand, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderBottom, "borderBottom", PropertyDomain::kStyle,
                       PropertyValueType::kBorderShorthand, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBorderLeft, "borderLeft", PropertyDomain::kStyle,
                       PropertyValueType::kBorderShorthand, UpdateScope::kLayout},
    PropertyDefinition{PropertyId::kBoxShadow, "boxShadow", PropertyDomain::kStyle,
                       PropertyValueType::kBoxShadow, UpdateScope::kPaint},
    PropertyDefinition{PropertyId::kOverflow, "overflow", PropertyDomain::kStyle,
                       PropertyValueType::kOverflow, UpdateScope::kPaint},
};
#include "core/component/generated_property_support.inc"

template <typename T, size_t N, typename Key>
consteval auto SortedIndex(const std::array<T, N>& definitions, Key key) {
  std::array<const T*, N> index{};
  for (size_t i = 0; i < N; ++i) {
    index[i] = &definitions[i];
  }
  // Preserve declaration order among shared names such as props.orientation.
  std::ranges::sort(index, [&](const T* left, const T* right) {
    const auto order = key(left) <=> key(right);
    return order == 0 ? left < right : order < 0;
  });
  return index;
}

constexpr auto ComponentKey = [](const ComponentDefinition* component) { return component->name; };
constexpr auto PropertyKey = [](const PropertyDefinition* property) {
  return std::pair{property->domain, property->name};
};
struct InternalDefinition {
  PropertyDomain domain;
  std::string_view name;
  InternalProperty id;
};

constexpr std::array kInternalDefinitions = {
    InternalDefinition{PropertyDomain::kProps, "longPressAction",
                       InternalProperty::kLongPressAction},
    InternalDefinition{PropertyDomain::kProps, "listItems", InternalProperty::kListItems},
    InternalDefinition{PropertyDomain::kProps, "virtualList", InternalProperty::kVirtualList},
    InternalDefinition{PropertyDomain::kProps, "inputAction", InternalProperty::kInputAction},
    InternalDefinition{PropertyDomain::kProps, "changeAction", InternalProperty::kChangeAction},
    InternalDefinition{PropertyDomain::kProps, "changeEndAction",
                       InternalProperty::kChangeEndAction},
    InternalDefinition{PropertyDomain::kProps, "loadAction", InternalProperty::kLoadAction},
    InternalDefinition{PropertyDomain::kProps, "errorAction", InternalProperty::kErrorAction},
    InternalDefinition{PropertyDomain::kStyle, "flexDirection", InternalProperty::kFlexDirection},
};
constexpr auto InternalKey = [](const InternalDefinition* property) {
  return std::pair{property->domain, property->name};
};
constexpr auto kInternalByName = SortedIndex(kInternalDefinitions, InternalKey);

constexpr auto kComponentsByName = SortedIndex(components, ComponentKey);
constexpr auto kPropertiesByName = SortedIndex(kProperties, PropertyKey);
constexpr auto kComponentsByType = [] {
  std::array<const ComponentDefinition*, 256> index{};
  for (const auto& component : components) {
    index[static_cast<uint8_t>(component.type)] = &component;
  }
  return index;
}();

std::optional<double> ParseStyleLength(std::string_view text) {
  // Style strings historically accept the C locale's radix and hexadecimal strtod syntax.
  // Decimal expressions always use a dot. Share their parser when both grammars agree.
  text = text.substr(0, text.find('\0'));
  std::optional<double> number;
  if (std::string_view(std::localeconv()->decimal_point) == ".") {
    number = ParseDouble(text);
  }
  if (!number) {
    const std::string terminated(text);
    char* end = nullptr;
    const double parsed = std::strtod(terminated.c_str(), &end);
    if (end == terminated.c_str() || *end || !std::isfinite(parsed)) {
      return std::nullopt;
    }
    number = parsed;
  }
  return *number >= 0 && *number <= 10000 ? number : std::nullopt;
}

bool Supports(ComponentType component, PropertyId property) {
  if (auto generated = GeneratedSupports(component, property)) {
    return *generated;
  }
  switch (property) {
    case PropertyId::kSrc:
    case PropertyId::kMode:
      return component == ComponentType::kImage;
    default:
      return true;
  }
}
}  // namespace

std::optional<BorderShorthand> ParseBorderShorthand(std::string_view input) {
  const std::locale locale;
  const auto& spaces = std::use_facet<std::ctype<char>>(locale);
  BorderShorthand result;
  bool has_width = false;
  bool has_style = false;
  bool has_color = false;
  while (!input.empty()) {
    const auto* end = input.data() + input.size();
    const auto* begin = spaces.scan_not(std::ctype_base::space, input.data(), end);
    if (begin == end) {
      break;
    }
    const auto* next = spaces.scan_is(std::ctype_base::space, begin, end);
    std::string_view part(begin, next);
    input.remove_prefix(next - input.data());
    if (part[0] == '#') {
      if (has_color || !IsValidHexColor(part)) {
        return std::nullopt;
      }
      result.color = part;
      has_color = true;
    } else if (part == "solid" || part == "dashed" || part == "dotted" || part == "double" ||
               part == "groove" || part == "ridge" || part == "inset" || part == "outset" ||
               part == "hidden" || part == "none") {
      if (has_style) {
        return std::nullopt;
      }
      result.style = part;
      has_style = true;
    } else {
      if (has_width) {
        return std::nullopt;
      }
      if (part.ends_with("px")) {
        part.remove_suffix(2);
      }
      const auto width = ParseStyleLength(part);
      if (!width) {
        return std::nullopt;
      }
      result.width = *width;
      has_width = true;
    }
  }
  return has_width && has_style && has_color ? std::optional(result) : std::nullopt;
}

const ComponentDefinition* FindComponent(std::string_view name) {
  const auto it = std::ranges::lower_bound(kComponentsByName, name, {}, ComponentKey);
  return it != kComponentsByName.end() && (*it)->name == name ? *it : nullptr;
}

bool IsCatalogPlatformComponent(std::string_view name) {
  return GeneratedIsPlatformComponent(name);
}

std::optional<std::string_view> CatalogPlatformPropType(std::string_view component,
                                                        std::string_view name) {
  return GeneratedPlatformPropType(component, name);
}

size_t CatalogPlatformPropCount(std::string_view component) {
  return GeneratedPlatformPropCount(component);
}

bool CatalogPlatformChildren(std::string_view component) {
  return GeneratedPlatformChildren(component);
}

bool CatalogSupportsNodeField(std::string_view component, std::string_view field) {
  return GeneratedSupportsNodeField(component, field);
}

const PropertyDefinition* PropertyById(uint16_t id) {
  static const auto by_id = [] {
    std::array<const PropertyDefinition*, 256> result{};
    for (auto& property : kProperties) {
      result[static_cast<uint8_t>(property.id)] = &property;
    }
    return result;
  }();
  return id < by_id.size() ? by_id[id] : nullptr;
}

std::string_view ComponentName(ComponentType type) {
  const auto* component = kComponentsByType[static_cast<uint8_t>(type)];
  return component ? component->name : std::string_view{};
}

std::optional<InternalProperty> FindInternalProperty(PropertyDomain domain, std::string_view name) {
  const auto key = std::pair{domain, name};
  const auto it = std::ranges::lower_bound(kInternalByName, key, {}, InternalKey);
  if (it == kInternalByName.end() || InternalKey(*it) != key) {
    return std::nullopt;
  }
  return (*it)->id;
}

bool IsGestureEvent(std::string_view name) { return IsGestureEvent(ParseEnum<EventName>(name)); }

const EventDefinition* FindEvent(ComponentType component, std::string_view name) {
  static constexpr EventDefinition kPress{"press", EventPayloadType::kObject};
  static constexpr EventDefinition kLoad{"load", EventPayloadType::kObject};
  static constexpr EventDefinition kError{"error", EventPayloadType::kObject};
  static constexpr EventDefinition kChange{"change", EventPayloadType::kObject};
  static constexpr EventDefinition kChangeEnd{"changeEnd", EventPayloadType::kObject};
  if (component == ComponentType::kSlider && name == kChangeEnd.name) {
    return &kChangeEnd;
  }
  if (component == ComponentType::kTabs && name == kChange.name) {
    return &kChange;
  }
  if (component == ComponentType::kCheckBox || component == ComponentType::kSwitch ||
      component == ComponentType::kSlider) {
    return name == kChange.name ? &kChange : nullptr;
  }
  static constexpr EventDefinition kInput{"input", EventPayloadType::kObject};
  if (component == ComponentType::kTextField && name == kInput.name) {
    return &kInput;
  }
  if (component == ComponentType::kImage) {
    if (name == kLoad.name) {
      return &kLoad;
    }
    if (name == kError.name) {
      return &kError;
    }
  }
  static constexpr EventDefinition kLongPress{"longPress", EventPayloadType::kObject};
  if (!IsGestureEvent(name)) {
    return nullptr;
  }
  for (const auto& definition : components) {
    if (definition.type == component && definition.support == ComponentSupport::kImplemented) {
      return name == kPress.name ? &kPress : &kLongPress;
    }
  }
  return nullptr;
}

const PropertyDefinition* FindProperty(ComponentType component, PropertyDomain domain,
                                       std::string_view name) {
  const auto* definition = kComponentsByType[static_cast<uint8_t>(component)];
  if (definition && definition->support == ComponentSupport::kPlaceholder) {
    return nullptr;
  }
  const auto key = std::pair{domain, name};
  for (const auto* property : std::ranges::equal_range(kPropertiesByName, key, {}, PropertyKey)) {
    if (Supports(component, property->id)) {
      return property;
    }
  }
  return nullptr;
}

namespace {
bool Reject(std::string* error, std::string message) {
  if (error) {
    *error = std::move(message);
  }
  return false;
}

bool InRange(const Value& value, double min, double max) {
  const auto* number = value.As<double>();
  return number && *number >= min && *number <= max;
}

bool IsWidth(const Value& value) { return InRange(value, 0, 10000); }

bool IsKeyword(const Value& value, std::initializer_list<std::string_view> keywords) {
  const auto* text = value.As<std::string>();
  return text && std::ranges::find(keywords, *text) != keywords.end();
}

bool IsRadiusNumber(const Value& item) {
  if (item.Is<double>()) {
    return IsWidth(item);
  }
  auto text = item.As<std::string>();
  if (!text || text->size() < 2 || text->back() != '%') {
    return false;
  }
  return text->front() >= '0' && text->front() <= '9' &&
         ParseStyleLength(std::string_view(*text).substr(0, text->size() - 1)).has_value();
}

bool IsCornerRadius(const Value& item) {
  if (IsRadiusNumber(item)) {
    return true;
  }
  auto pair = item.As<Value::Array>();
  return pair && pair->size() == 2 && IsRadiusNumber((*pair)[0]) && IsRadiusNumber((*pair)[1]);
}

bool IsBorderColor(const Value& item) {
  auto color = item.As<std::string>();
  return color && IsValidHexColor(*color);
}

template <NamedEnum E>
bool IsEnumValue(const Value& value) {
  auto text = value.AsString();
  return text && ParseEnum<E>(*text).has_value();
}

bool IsBorderStyle(const Value& item) { return IsEnumValue<BorderLineStyle>(item); }

bool ValidSides(const Value& value, bool (*valid)(const Value&)) {
  if (valid(value)) {
    return true;
  }
  const auto* parts = value.As<Value::Array>();
  return parts && !parts->empty() && parts->size() <= 4 && std::ranges::all_of(*parts, valid);
}

bool ValidateShadowLayer(const Value& layer, std::string* error) {
  auto tuple = layer.As<Value::Array>();
  if (!tuple || tuple->size() != 6) {
    return Reject(error, "each shadow must have six values");
  }

  for (size_t i = 0; i < 4; ++i) {
    if (!InRange((*tuple)[i], i == 2 ? 0 : -10000, 10000)) {
      return Reject(error, "invalid shadow length");
    }
  }
  auto inset = (*tuple)[4].As<double>();
  if (!inset || (*inset != 0 && *inset != 1) || !IsBorderColor((*tuple)[5])) {
    return Reject(error, "shadow requires inset 0/1 and #RRGGBB/#RRGGBBAA color");
  }

  return true;
}

bool ValidateBoxShadow(const Value& value, std::string* error) {
  auto layers = value.As<Value::Array>();
  if (!layers) {
    return Reject(error, "must be an array of [x, y, blur, spread, inset, color]");
  }

  return std::ranges::all_of(*layers,
                             [&](const Value& layer) { return ValidateShadowLayer(layer, error); });
}

bool ValidateRadiusShorthand(const Value& value, std::string* error) {
  if (IsRadiusNumber(value)) {
    return true;
  }
  auto corners = value.As<Value::Array>();
  if (!corners || corners->empty() || corners->size() > 4) {
    return Reject(error, "must be a number or 1 to 4 corner radii");
  }

  return std::ranges::all_of(*corners, IsCornerRadius) ||
         Reject(error, "each corner must be a number or [horizontal, vertical]");
}

bool ValidateString(PropertyId id, const Value& value, std::string* error) {
  if (id == PropertyId::kAxis || id == PropertyId::kDividerOrientation) {
    return IsKeyword(value, {"vertical", "horizontal"}) || Reject(error, "invalid divider axis");
  }
  if (id == PropertyId::kShape) {
    return IsKeyword(value, {"circle", "square"}) || Reject(error, "must be circle or square");
  }
  auto text = value.As<std::string>();
  if (!text) {
    return Reject(error, "must be string");
  }
  return id != PropertyId::kValue || text->find_first_of("\r\n") == std::string::npos ||
         Reject(error, "must be single-line text");
}

bool ValidateSpanField(bool image, const std::string& key, const Value& item, std::string* error) {
  if (key == "type") {
    return true;
  }
  if (key == "action" || (image && key == "url") || (!image && key == "text")) {
    return item.Is<std::string>() || Reject(error, "expected span string");
  }
  if (image && key == "align") {
    return IsKeyword(item, {"baseline", "center", "top", "bottom"}) ||
           Reject(error, "invalid image alignment");
  }
  if (!image && (key == "italic" || key == "underline" || key == "strikethrough")) {
    return item.Is<bool>() || Reject(error, "expected boolean");
  }
  if (!image &&
      (key == "fontSize" || key == "fontWeight" || key == "color" || key == "backgroundColor")) {
    return ValidateProperty(*FindProperty(ComponentType::kText, PropertyDomain::kStyle, key), item,
                            error);
  }
  if ((image &&
       (key == "width" || key == "height" || key == "marginLeft" || key == "marginRight")) ||
      (!image && key == "borderRadius")) {
    return IsWidth(item) || Reject(error, "invalid span dimension");
  }
  return Reject(error, "unsupported span field: " + key);
}

bool ValidateSpan(const Value& span, std::string* error) {
  const auto* fields = span.As<Value::Object>();
  if (!fields || !fields->contains("type")) {
    return Reject(error, "span requires type");
  }
  const auto* type = fields->at("type").As<std::string>();
  if (!type || (*type != "image" && *type != "text")) {
    return Reject(error, "invalid span type");
  }
  const bool image = *type == "image";
  if (image ? !(fields->contains("url") && fields->contains("width") && fields->contains("height"))
            : !fields->contains("text")) {
    return Reject(error, "missing span content");
  }
  for (const auto& [key, item] : *fields) {
    if (!ValidateSpanField(image, key, item, error)) {
      return false;
    }
  }
  return true;
}

bool ValidateRichSpans(const Value& value, std::string* error) {
  const auto* spans = value.As<Value::Array>();
  if (!spans) {
    return Reject(error, "expected spans array");
  }

  return std::ranges::all_of(*spans, [&](const Value& span) { return ValidateSpan(span, error); });
}

bool ValidateNumericRange(PropertyValueType type, const Value& value, std::string* error) {
  auto number = value.As<double>();
  if (!number || !std::isfinite(*number) ||
      (type == PropertyValueType::kLetterSpacing ? (*number < -20 || *number > 100)
                                                 : (*number < 0 || *number > 10000))) {
    return Reject(error, type == PropertyValueType::kLetterSpacing ? "must be number in [-20,100]"
                                                                   : "must be number in [0,10000]");
  }
  if (type == PropertyValueType::kLineHeight && *number > 512) {
    return Reject(error, "must be number in [0,512]");
  }
  if (type == PropertyValueType::kAspectRatio && *number == 0) {
    return Reject(error, "must be positive");
  }
  if (type == PropertyValueType::kFontSize && (*number < 1 || *number > 256)) {
    return Reject(error, "must be number in [1,256]");
  }
  if (type == PropertyValueType::kFontWeight &&
      (*number < 100 || *number > 900 || std::fmod(*number, 100) != 0)) {
    return Reject(error, "must be 100, 200, ..., 900");
  }
  if (type == PropertyValueType::kMaxLines && (*number != std::floor(*number) || *number > 100)) {
    return Reject(error, "must be integer in [0,100]");
  }
  return true;
}

}  // namespace

bool ValidateProperty(const PropertyDefinition& property, const Value& value, std::string* error) {
  switch (property.type) {
    case PropertyValueType::kBoxShadow:
      return ValidateBoxShadow(value, error);
    case PropertyValueType::kBorderShorthand: {
      auto shorthand = value.As<std::string>();
      return (shorthand && ParseBorderShorthand(*shorthand)) ||
             Reject(error, "must contain width, style and #RRGGBB/#RRGGBBAA color");
    }
    case PropertyValueType::kBorderWidths:
      return ValidSides(value, IsWidth) ||
             Reject(error, "must be a nonnegative number or 1 to 4 widths");
    case PropertyValueType::kBorderColors:
      return ValidSides(value, IsBorderColor) ||
             Reject(error, "must be #RRGGBB/#RRGGBBAA or 1 to 4 colors");
    case PropertyValueType::kBorderStyles:
      return ValidSides(value, IsBorderStyle) ||
             Reject(error, "must be a border style or 1 to 4 styles");
    case PropertyValueType::kBorderStyle:
      return IsBorderStyle(value) || Reject(error, "invalid border style");
    case PropertyValueType::kCornerRadius:
      return IsCornerRadius(value) ||
             Reject(error, "must be a nonnegative number or [horizontal, vertical]");
    case PropertyValueType::kRadiusShorthand:
      return ValidateRadiusShorthand(value, error);
    case PropertyValueType::kDisplay:
      return IsEnumValue<DisplayMode>(value) || Reject(error, "must be flex or none");
    case PropertyValueType::kPosition:
      return IsEnumValue<PositionMode>(value) || Reject(error, "must be relative or absolute");
    case PropertyValueType::kOffset:
      return InRange(value, -10000, 10000) || Reject(error, "must be number in [-10000,10000]");
    case PropertyValueType::kOpacity:
      return InRange(value, 0, 1) || Reject(error, "must be number in [0,1]");
    case PropertyValueType::kNumber: {
      const auto* n = value.As<double>();
      return (n && std::isfinite(*n) && (property.id != PropertyId::kStep || *n > 0)) ||
             Reject(error, "must be a finite number (step must be positive)");
    }
    case PropertyValueType::kString:
      return ValidateString(property.id, value, error);
    case PropertyValueType::kColor: {
      return IsBorderColor(value) || Reject(error, "must be #RRGGBB or #RRGGBBAA");
    }
    case PropertyValueType::kImageMode:
      return IsEnumValue<ImageMode>(value) ||
             Reject(error, "must be scaleToFill, aspectFit, aspectFill or center");
    case PropertyValueType::kImageFit:
      return IsKeyword(value, {"fill", "contain", "cover", "none", "scaleDown"}) ||
             Reject(error, "must be fill, contain, cover, none or scaleDown");
    case PropertyValueType::kTextAlign:
      return IsKeyword(value, {"left", "center", "right"}) ||
             Reject(error, "must be left, center or right");
    case PropertyValueType::kBoolean:
      return value.Is<bool>() || Reject(error, "must be boolean");
    case PropertyValueType::kArray:
      if (property.id == PropertyId::kSpans) {
        return ValidateRichSpans(value, error);
      }
      return value.Is<Value::Array>() || Reject(error, "must be array");
    case PropertyValueType::kOverflow:
      return IsKeyword(value, {"hidden", "visible"}) || Reject(error, "must be hidden or visible");
    case PropertyValueType::kDimension: {
      if (auto keyword = value.As<std::string>()) {
        return *keyword == "auto" || Reject(error, "must be number in [0,10000] or auto");
      }
      break;
    }
    default:
      break;
  }
  return ValidateNumericRange(property.type, value, error);
}

void ApplyLayoutProperty(PropertyId property, float value, LayoutStyle* style) {
  switch (property) {
    case PropertyId::kHeight:
      style->height = value;
      break;
    case PropertyId::kWidth:
      style->width = value;
      break;
    case PropertyId::kMinHeight:
      style->min_height = value;
      break;
    case PropertyId::kMinWidth:
      style->min_width = value;
      break;
    case PropertyId::kMaxHeight:
      style->max_height = value;
      break;
    case PropertyId::kMaxWidth:
      style->max_width = value;
      break;
    case PropertyId::kGap:
      style->gap = value;
      break;
    case PropertyId::kPadding:
      style->padding = value;
      break;
    case PropertyId::kFlexGrow:
      style->flex_grow = value;
      break;
    case PropertyId::kFlexShrink:
      style->flex_shrink = value;
      break;
    case PropertyId::kAspectRatio:
      style->aspect_ratio = value;
      break;
    default:
      break;
  }
}

void ApplyDimensionProperty(PropertyId property, const Value& value, LayoutStyle* style) {
  const auto* number = value.As<double>();
  const auto dimension = number ? std::optional<float>(static_cast<float>(*number)) : std::nullopt;
  if (property == PropertyId::kWidth) {
    style->width = dimension;
  } else if (property == PropertyId::kHeight) {
    style->height = dimension;
  }
}

bool AffectsLayout(UpdateScope scope) {
  return scope == UpdateScope::kLayout || scope == UpdateScope::kMeasure ||
         scope == UpdateScope::kStructure;
}
}  // namespace templatex
