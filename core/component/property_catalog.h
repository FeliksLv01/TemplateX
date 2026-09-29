#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include "core/component/component_node.h"
#include "core/value/value.h"

namespace templatex {

enum class PropertyDomain : uint8_t { kProps, kStyle };
enum class PropertyId : uint8_t {
  kText, kDisabled, kItems, kHeight, kWidth, kMinHeight, kMinWidth,
  kMaxHeight, kMaxWidth, kGap, kPadding, kFlexGrow, kFlexShrink,
  kFontSize, kFontWeight, kMaxLines, kUrl, kDescription, kFit, kAspectRatio,
  kSrc, kMode, kPlaceholder, kBackgroundColor, kColor, kTextAlign, kLineHeight, kLetterSpacing
};
enum class PropertyValueType : uint8_t { kString, kBoolean, kArray, kLength, kDimension, kFontSize, kFontWeight, kMaxLines, kImageFit, kAspectRatio, kImageMode, kColor, kTextAlign, kLineHeight, kLetterSpacing };
enum class UpdateScope : uint8_t { kPaint = 1, kMeasure = 2, kLayout = 4, kStructure = 8, kEvent = 16 };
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
std::string_view ComponentName(ComponentType type);
const PropertyDefinition* FindProperty(ComponentType component, PropertyDomain domain, std::string_view name);
// Events are declared by the component catalog, not inferred from JSON listeners.
const EventDefinition* FindEvent(ComponentType component, std::string_view name);
bool ValidateProperty(const PropertyDefinition& property, const Value& value, std::string* error);
void ApplyLayoutProperty(PropertyId property, float value, LayoutStyle* style);
void ApplyDimensionProperty(PropertyId property, const Value& value, LayoutStyle* style);
bool AffectsLayout(UpdateScope scope);

}  // namespace templatex
