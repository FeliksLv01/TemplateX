#ifndef TEMPLATEX_CORE_COMPONENT_PROPERTY_CATALOG_H_
#define TEMPLATEX_CORE_COMPONENT_PROPERTY_CATALOG_H_

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "core/component/component_node.h"
#include "core/value/value.h"

namespace templatex {

enum class PropertyDomain : uint8_t { kProps, kStyle };
enum class EventName : uint8_t { kPress, kLongPress, kChange, kChangeEnd, kInput, kLoad, kError };
template <>
struct EnumNames<EventName> {
  static constexpr std::array<std::string_view, 7> kNames = {
      "press", "longPress", "change", "changeEnd", "input", "load", "error"};
};

enum class InternalProperty : uint8_t {
  kLongPressAction,
  kListItems,
  kVirtualList,
  kInputAction,
  kChangeAction,
  kChangeEndAction,
  kLoadAction,
  kErrorAction,
  kFlexDirection
};
std::optional<InternalProperty> FindInternalProperty(PropertyDomain domain, std::string_view name);

enum class PropertyId : uint8_t {
  kDisplay,
  kPosition,
  kTop,
  kRight,
  kBottom,
  kLeft,
  kOpacity,
  kText,
  kValue,
  kChecked,
  kIndeterminate,
  kShape,
  kCheckedColor,
  kUncheckedBorderColor,
  kCheckmarkColor,
  kDisabledFillColor,
  kReadOnly,
  kDisabled,
  kItems,
  kOrientation,
  kScrollBarEnable,
  kHeight,
  kWidth,
  kMinHeight,
  kMinWidth,
  kMaxHeight,
  kMaxWidth,
  kGap,
  kPadding,
  kFlexGrow,
  kFlexShrink,
  kFontSize,
  kFontWeight,
  kMaxLines,
  kUrl,
  kDescription,
  kFit,
  kAspectRatio,
  kSrc,
  kMode,
  kPlaceholder,
  kBackgroundColor,
  kColor,
  kTextAlign,
  kLineHeight,
  kLetterSpacing,
  kBorderRadius,
  kBorderTopLeftRadius,
  kBorderTopRightRadius,
  kBorderBottomRightRadius,
  kBorderBottomLeftRadius,
  kOverflow,
  kBorderWidth,
  kBorderTopWidth,
  kBorderRightWidth,
  kBorderBottomWidth,
  kBorderLeftWidth,
  kBorderColor,
  kBorderTopColor,
  kBorderRightColor,
  kBorderBottomColor,
  kBorderLeftColor,
  kBorderStyle,
  kBorderTopStyle,
  kBorderRightStyle,
  kBorderBottomStyle,
  kBorderLeftStyle,
  kBorder,
  kBorderTop,
  kBorderRight,
  kBorderBottom,
  kBorderLeft,
  kBoxShadow,
  kSpans,
  kSliderValue,
  kDividerOrientation,
  kAxis,
  kDividerColor,
  kThickness,
  kMin,
  kMax,
  kStep,
  kOnColor,
  kOffColor,
  kThumbColor,
  kActiveTrackColor,
  kInactiveTrackColor,
  kSpanCount,
  kSelectedIndex,
  kTitles,
  kTabBarHeight,
  kIndicatorColor,
  kActiveTextColor,
  kInactiveTextColor,
};
enum class BorderLineStyle : uint8_t {
  kSolid,
  kDashed,
  kDotted,
  kDouble,
  kGroove,
  kRidge,
  kInset,
  kOutset,
  kHidden,
  kNone
};
template <>
struct EnumNames<BorderLineStyle> {
  static constexpr std::array<std::string_view, 10> kNames = {
      "solid", "dashed", "dotted", "double", "groove",
      "ridge", "inset",  "outset", "hidden", "none"};
};

enum class ImageMode : uint8_t { kScaleToFill, kAspectFit, kAspectFill, kCenter };
template <>
struct EnumNames<ImageMode> {
  static constexpr std::array<std::string_view, 4> kNames = {"scaleToFill", "aspectFit",
                                                             "aspectFill", "center"};
};

enum class DisplayMode : uint8_t { kFlex, kNone };
template <>
struct EnumNames<DisplayMode> {
  static constexpr std::array<std::string_view, 2> kNames = {"flex", "none"};
};

enum class PositionMode : uint8_t { kRelative, kAbsolute };
template <>
struct EnumNames<PositionMode> {
  static constexpr std::array<std::string_view, 2> kNames = {"relative", "absolute"};
};

enum class PropertyValueType : uint8_t {
  kDisplay,
  kPosition,
  kOffset,
  kOpacity,
  kString,
  kBoolean,
  kArray,
  kLength,
  kDimension,
  kFontSize,
  kFontWeight,
  kMaxLines,
  kImageFit,
  kAspectRatio,
  kImageMode,
  kColor,
  kTextAlign,
  kLineHeight,
  kLetterSpacing,
  kOverflow,
  kCornerRadius,
  kRadiusShorthand,
  kBorderWidths,
  kBorderColors,
  kBorderStyles,
  kBorderStyle,
  kBorderShorthand,
  kBoxShadow,
  kNumber
};

struct BorderShorthand {
  double width = 0;
  std::string style;
  std::string color;
  bool operator==(const BorderShorthand&) const = default;
};

std::optional<BorderShorthand> ParseBorderShorthand(std::string_view input);
enum class UpdateScope : uint8_t {
  kPaint = 1,
  kMeasure = 2,
  kLayout = 4,
  kStructure = 8,
  kEvent = 16
};

struct PropertyDefinition {
  PropertyId id;
  std::string_view name;
  PropertyDomain domain;
  PropertyValueType type;
  UpdateScope scope;
};

enum class ComponentSupport : uint8_t { kImplemented, kPlaceholder };

struct ComponentDefinition {
  ComponentType type;
  std::string_view name;
  bool can_have_children;
  ComponentSupport support;
};
enum class EventPayloadType : uint8_t { kObject };

struct EventDefinition {
  std::string_view name;
  EventPayloadType payload_type;
};

const ComponentDefinition* FindComponent(std::string_view name);
const PropertyDefinition* PropertyById(uint16_t id);
bool IsCatalogPlatformComponent(std::string_view name);
std::optional<std::string_view> CatalogPlatformPropType(std::string_view component,
                                                        std::string_view name);
size_t CatalogPlatformPropCount(std::string_view component);
bool CatalogPlatformChildren(std::string_view component);
bool CatalogSupportsNodeField(std::string_view component, std::string_view field);
std::string_view ComponentName(ComponentType type);
const PropertyDefinition* FindProperty(ComponentType component, PropertyDomain domain,
                                       std::string_view name);
constexpr bool IsGestureEvent(std::optional<EventName> name) {
  return name == EventName::kPress || name == EventName::kLongPress;
}
bool IsGestureEvent(std::string_view name);
// Events are declared by the component catalog, not inferred from JSON listeners.
const EventDefinition* FindEvent(ComponentType component, std::string_view name);
bool ValidateProperty(const PropertyDefinition& property, const Value& value, std::string* error);
void ApplyLayoutProperty(PropertyId property, float value, LayoutStyle* style);
void ApplyDimensionProperty(PropertyId property, const Value& value, LayoutStyle* style);
bool AffectsLayout(UpdateScope scope);

}  // namespace templatex

#endif  // TEMPLATEX_CORE_COMPONENT_PROPERTY_CATALOG_H_
