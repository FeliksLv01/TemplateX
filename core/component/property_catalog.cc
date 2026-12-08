#include "core/component/property_catalog.h"

#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <sstream>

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
  std::istringstream stream{std::string(input)};
  std::string part;
  BorderShorthand result;
  bool has_width = false;
  bool has_style = false;
  bool has_color = false;
  while (stream >> part) {
    if (part[0] == '#') {
      if (has_color || (part.size() != 7 && part.size() != 9)) {
        return std::nullopt;
      }
      for (size_t i = 1; i < part.size(); ++i) {
        if (!std::isxdigit(static_cast<unsigned char>(part[i]))) {
          return std::nullopt;
        }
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
        part.resize(part.size() - 2);
      }
      char* end = nullptr;
      const double width = std::strtod(part.c_str(), &end);
      if (end == part.c_str() || *end || !std::isfinite(width) || width < 0 || width > 10000) {
        return std::nullopt;
      }
      result.width = width;
      has_width = true;
    }
  }
  return has_width && has_style && has_color ? std::optional(result) : std::nullopt;
}

const ComponentDefinition* FindComponent(std::string_view name) {
  for (const auto& definition : components) {
    if (definition.name == name) {
      return &definition;
    }
  }
  return nullptr;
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
  for (const auto& definition : components) {
    if (definition.type == type) {
      return definition.name;
    }
  }
  return {};
}

bool IsGestureEvent(std::string_view name) { return name == "press" || name == "longPress"; }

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
  for (const auto& definition : components) {
    if (definition.type == component && definition.support == ComponentSupport::kPlaceholder) {
      return nullptr;
    }
  }
  for (const auto& property : kProperties) {
    if (property.domain == domain && property.name == name && Supports(component, property.id)) {
      return &property;
    }
  }
  return nullptr;
}

bool ValidateProperty(const PropertyDefinition& property, const Value& value, std::string* error) {
  auto reject = [&](std::string message) {
    if (error) {
      *error = std::move(message);
    }
    return false;
  };
  auto radius_number = [](const Value& item) {
    auto n = std::get_if<double>(&item.storage());
    if (n) {
      return std::isfinite(*n) && *n >= 0 && *n <= 10000;
    }
    auto text = std::get_if<std::string>(&item.storage());
    if (!text || text->size() < 2 || text->back() != '%') {
      return false;
    }
    const auto number = text->substr(0, text->size() - 1);
    if (number[0] < '0' || number[0] > '9') {
      return false;
    }
    char* end = nullptr;
    const double percent = std::strtod(number.c_str(), &end);
    return end != number.c_str() && !*end && std::isfinite(percent) && percent >= 0 &&
           percent <= 10000;
  };
  auto corner_radius = [&](const Value& item) {
    if (radius_number(item)) {
      return true;
    }
    auto pair = std::get_if<Value::Array>(&item.storage());
    return pair && pair->size() == 2 && radius_number((*pair)[0]) && radius_number((*pair)[1]);
  };
  auto border_color = [](const Value& item) {
    auto color = std::get_if<std::string>(&item.storage());
    if (!color || (color->size() != 7 && color->size() != 9) || (*color)[0] != '#') {
      return false;
    }
    for (size_t i = 1; i < color->size(); ++i) {
      if (!std::isxdigit(static_cast<unsigned char>((*color)[i]))) {
        return false;
      }
    }
    return true;
  };
  auto border_style = [](const Value& item) {
    auto name = std::get_if<std::string>(&item.storage());
    if (!name) {
      return false;
    }
    for (auto style : {"solid", "dashed", "dotted", "double", "groove", "ridge", "inset", "outset",
                       "hidden", "none"}) {
      if (*name == style) {
        return true;
      }
    }
    return false;
  };
  auto sides = [&](bool (*valid)(const Value&)) {
    if (valid(value)) {
      return true;
    }
    auto parts = std::get_if<Value::Array>(&value.storage());
    if (!parts || parts->empty() || parts->size() > 4) {
      return false;
    }
    for (const auto& part : *parts) {
      if (!valid(part)) {
        return false;
      }
    }
    return true;
  };
  switch (property.type) {
    case PropertyValueType::kBoxShadow: {
      auto layers = std::get_if<Value::Array>(&value.storage());
      if (!layers) {
        return reject("must be an array of [x, y, blur, spread, inset, color]");
      }
      for (const auto& layer : *layers) {
        auto tuple = std::get_if<Value::Array>(&layer.storage());
        if (!tuple || tuple->size() != 6) {
          return reject("each shadow must have six values");
        }
        for (size_t i = 0; i < 4; ++i) {
          auto n = std::get_if<double>(&(*tuple)[i].storage());
          if (!n || !std::isfinite(*n) || (i == 2 && *n < 0) || std::abs(*n) > 10000) {
            return reject("invalid shadow length");
          }
        }
        auto inset = std::get_if<double>(&(*tuple)[4].storage());
        if (!inset || (*inset != 0 && *inset != 1) || !border_color((*tuple)[5])) {
          return reject("shadow requires inset 0/1 and #RRGGBB/#RRGGBBAA color");
        }
      }
      return true;
    }
    case PropertyValueType::kBorderShorthand: {
      auto shorthand = std::get_if<std::string>(&value.storage());
      return (shorthand && ParseBorderShorthand(*shorthand)) ||
             reject("must contain width, style and #RRGGBB/#RRGGBBAA color");
    }
    case PropertyValueType::kBorderWidths:
      return sides(+[](const Value& item) {
               auto n = std::get_if<double>(&item.storage());
               return n && std::isfinite(*n) && *n >= 0 && *n <= 10000;
             }) ||
             reject("must be a nonnegative number or 1 to 4 widths");
    case PropertyValueType::kBorderColors:
      return sides(border_color) || reject("must be #RRGGBB/#RRGGBBAA or 1 to 4 colors");
    case PropertyValueType::kBorderStyles:
      return sides(border_style) || reject("must be a border style or 1 to 4 styles");
    case PropertyValueType::kBorderStyle:
      return border_style(value) || reject("invalid border style");
    case PropertyValueType::kCornerRadius:
      return corner_radius(value) ||
             reject("must be a nonnegative number or [horizontal, vertical]");
    case PropertyValueType::kRadiusShorthand: {
      if (radius_number(value)) {
        return true;
      }
      auto corners = std::get_if<Value::Array>(&value.storage());
      if (!corners || corners->empty() || corners->size() > 4) {
        return reject("must be a number or 1 to 4 corner radii");
      }
      for (const auto& corner : *corners) {
        if (!corner_radius(corner)) {
          return reject("each corner must be a number or [horizontal, vertical]");
        }
      }
      return true;
    }
    case PropertyValueType::kDisplay: {
      auto keyword = std::get_if<std::string>(&value.storage());
      return (keyword && (*keyword == "flex" || *keyword == "none")) ||
             reject("must be flex or none");
    }
    case PropertyValueType::kPosition: {
      auto keyword = std::get_if<std::string>(&value.storage());
      return (keyword && (*keyword == "relative" || *keyword == "absolute")) ||
             reject("must be relative or absolute");
    }
    case PropertyValueType::kOffset: {
      auto number = std::get_if<double>(&value.storage());
      return (number && std::isfinite(*number) && *number >= -10000 && *number <= 10000) ||
             reject("must be number in [-10000,10000]");
    }
    case PropertyValueType::kOpacity: {
      auto number = std::get_if<double>(&value.storage());
      return (number && std::isfinite(*number) && *number >= 0 && *number <= 1) ||
             reject("must be number in [0,1]");
    }
    case PropertyValueType::kNumber: {
      const auto* n = std::get_if<double>(&value.storage());
      return (n && std::isfinite(*n) && (property.id != PropertyId::kStep || *n > 0)) ||
             reject("must be a finite number (step must be positive)");
    }
    case PropertyValueType::kString:
      if (property.id == PropertyId::kAxis || property.id == PropertyId::kDividerOrientation) {
        const auto* axis = std::get_if<std::string>(&value.storage());
        return (axis && (*axis == "vertical" || *axis == "horizontal")) ||
               reject("invalid divider axis");
      }
      if (property.id == PropertyId::kShape) {
        const auto* shape = std::get_if<std::string>(&value.storage());
        return (shape && (*shape == "circle" || *shape == "square")) ||
               reject("must be circle or square");
      }
      if (property.id == PropertyId::kValue) {
        if (const auto* text = std::get_if<std::string>(&value.storage());
            text && text->find_first_of("\r\n") != std::string::npos) {
          return reject("must be single-line text");
        }
      }
      return std::get_if<std::string>(&value.storage()) != nullptr || reject("must be string");
    case PropertyValueType::kColor: {
      return border_color(value) || reject("must be #RRGGBB or #RRGGBBAA");
    }
    case PropertyValueType::kImageMode: {
      auto mode = std::get_if<std::string>(&value.storage());
      return (mode && (*mode == "scaleToFill" || *mode == "aspectFit" || *mode == "aspectFill" ||
                       *mode == "center")) ||
             reject("must be scaleToFill, aspectFit, aspectFill or center");
    }
    case PropertyValueType::kImageFit: {
      auto fit = std::get_if<std::string>(&value.storage());
      return (fit && (*fit == "fill" || *fit == "contain" || *fit == "cover" || *fit == "none" ||
                      *fit == "scaleDown")) ||
             reject("must be fill, contain, cover, none or scaleDown");
    }
    case PropertyValueType::kTextAlign: {
      auto align = std::get_if<std::string>(&value.storage());
      return (align && (*align == "left" || *align == "center" || *align == "right")) ||
             reject("must be left, center or right");
    }
    case PropertyValueType::kBoolean:
      return std::get_if<bool>(&value.storage()) != nullptr || reject("must be boolean");
    case PropertyValueType::kArray:
      if (property.id == PropertyId::kSpans) {
        const auto* spans = std::get_if<Value::Array>(&value.storage());
        if (!spans) {
          return reject("expected spans array");
        }
        for (const auto& span : *spans) {
          const auto* fields = std::get_if<Value::Object>(&span.storage());
          if (!fields || !fields->contains("type")) {
            return reject("span requires type");
          }
          const auto* type = std::get_if<std::string>(&fields->at("type").storage());
          if (!type || (*type != "image" && *type != "text")) {
            return reject("invalid span type");
          }
          const bool image = *type == "image";
          if (image ? !(fields->contains("url") && fields->contains("width") &&
                        fields->contains("height"))
                    : !fields->contains("text")) {
            return reject("missing span content");
          }
          for (const auto& [key, item] : *fields) {
            if (key == "type") {
              continue;
            }
            if (key == "action" || (image && key == "url") || (!image && key == "text")) {
              if (!std::get_if<std::string>(&item.storage())) {
                return reject("expected span string");
              }
            } else if (image && key == "align") {
              auto a = std::get_if<std::string>(&item.storage());
              if (!a || (*a != "baseline" && *a != "center" && *a != "top" && *a != "bottom")) {
                return reject("invalid image alignment");
              }
            } else if (!image &&
                       (key == "italic" || key == "underline" || key == "strikethrough")) {
              if (!std::get_if<bool>(&item.storage())) {
                return reject("expected boolean");
              }
            } else if (!image && (key == "fontSize" || key == "fontWeight" || key == "color" ||
                                  key == "backgroundColor")) {
              if (!ValidateProperty(
                      *FindProperty(ComponentType::kText, PropertyDomain::kStyle, key), item,
                      error)) {
                return false;
              }
            } else if ((image && (key == "width" || key == "height" || key == "marginLeft" ||
                                  key == "marginRight")) ||
                       (!image && key == "borderRadius")) {
              auto n = std::get_if<double>(&item.storage());
              if (!n || !std::isfinite(*n) || *n < 0 || *n > 10000) {
                return reject("invalid span dimension");
              }
            } else {
              return reject("unsupported span field: " + key);
            }
          }
        }
        return true;
      }
      return std::get_if<Value::Array>(&value.storage()) != nullptr || reject("must be array");
    case PropertyValueType::kOverflow: {
      auto keyword = std::get_if<std::string>(&value.storage());
      return (keyword && (*keyword == "hidden" || *keyword == "visible")) ||
             reject("must be hidden or visible");
    }
    case PropertyValueType::kDimension: {
      if (auto keyword = std::get_if<std::string>(&value.storage())) {
        return *keyword == "auto" || reject("must be number in [0,10000] or auto");
      }
      break;
    }
    default:
      break;
  }
  auto number = std::get_if<double>(&value.storage());
  if (!number || !std::isfinite(*number) ||
      (property.type == PropertyValueType::kLetterSpacing ? (*number < -20 || *number > 100)
                                                          : (*number < 0 || *number > 10000))) {
    return reject(property.type == PropertyValueType::kLetterSpacing
                      ? "must be number in [-20,100]"
                      : "must be number in [0,10000]");
  }
  if (property.type == PropertyValueType::kLineHeight && *number > 512) {
    return reject("must be number in [0,512]");
  }
  if (property.type == PropertyValueType::kAspectRatio && *number == 0) {
    return reject("must be positive");
  }
  if (property.type == PropertyValueType::kFontSize && (*number < 1 || *number > 256)) {
    return reject("must be number in [1,256]");
  }
  if (property.type == PropertyValueType::kFontWeight &&
      (*number < 100 || *number > 900 || std::fmod(*number, 100) != 0)) {
    return reject("must be 100, 200, ..., 900");
  }
  if (property.type == PropertyValueType::kMaxLines &&
      (*number != std::floor(*number) || *number > 100)) {
    return reject("must be integer in [0,100]");
  }
  return true;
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
  const auto* number = std::get_if<double>(&value.storage());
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
