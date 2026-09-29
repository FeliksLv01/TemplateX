#include "core/component/property_catalog.h"

#include <array>
#include <cctype>
#include <cmath>

namespace templatex {
namespace {
constexpr std::array components = {
  ComponentDefinition{ComponentType::kView, "View", true, ComponentSupport::kImplemented},
  ComponentDefinition{ComponentType::kColumn, "Column", true, ComponentSupport::kImplemented},
  ComponentDefinition{ComponentType::kRow, "Row", true, ComponentSupport::kImplemented},
  ComponentDefinition{ComponentType::kText, "Text", false, ComponentSupport::kImplemented},
  ComponentDefinition{ComponentType::kButton, "Button", false, ComponentSupport::kImplemented},
  ComponentDefinition{ComponentType::kList, "List", false, ComponentSupport::kImplemented},
  ComponentDefinition{ComponentType::kAudioPlayer, "AudioPlayer", false, ComponentSupport::kPlaceholder},
  ComponentDefinition{ComponentType::kCard, "Card", true, ComponentSupport::kImplemented},
  ComponentDefinition{ComponentType::kCheckBox, "CheckBox", false, ComponentSupport::kPlaceholder},
  ComponentDefinition{ComponentType::kChoicePicker, "ChoicePicker", false, ComponentSupport::kPlaceholder},
  ComponentDefinition{ComponentType::kDateTimeInput, "DateTimeInput", false, ComponentSupport::kPlaceholder},
  ComponentDefinition{ComponentType::kDivider, "Divider", false, ComponentSupport::kPlaceholder},
  ComponentDefinition{ComponentType::kIcon, "Icon", false, ComponentSupport::kPlaceholder},
  ComponentDefinition{ComponentType::kImage, "Image", false, ComponentSupport::kImplemented},
  ComponentDefinition{ComponentType::kModal, "Modal", false, ComponentSupport::kPlaceholder},
  ComponentDefinition{ComponentType::kSlider, "Slider", false, ComponentSupport::kPlaceholder},
  ComponentDefinition{ComponentType::kTabs, "Tabs", false, ComponentSupport::kPlaceholder},
  ComponentDefinition{ComponentType::kTextField, "TextField", false, ComponentSupport::kPlaceholder},
  ComponentDefinition{ComponentType::kVideo, "Video", false, ComponentSupport::kPlaceholder},
};
constexpr std::array properties = {
  PropertyDefinition{PropertyId::kText, "text", PropertyDomain::kProps, PropertyValueType::kString, UpdateScope::kMeasure},
  PropertyDefinition{PropertyId::kDisabled, "disabled", PropertyDomain::kProps, PropertyValueType::kBoolean, UpdateScope::kEvent},
  PropertyDefinition{PropertyId::kItems, "items", PropertyDomain::kProps, PropertyValueType::kArray, UpdateScope::kStructure},
  PropertyDefinition{PropertyId::kUrl, "url", PropertyDomain::kProps, PropertyValueType::kString, UpdateScope::kPaint},
  PropertyDefinition{PropertyId::kDescription, "description", PropertyDomain::kProps, PropertyValueType::kString, UpdateScope::kPaint},
  PropertyDefinition{PropertyId::kFit, "fit", PropertyDomain::kProps, PropertyValueType::kImageFit, UpdateScope::kPaint},
  PropertyDefinition{PropertyId::kSrc, "src", PropertyDomain::kProps, PropertyValueType::kString, UpdateScope::kPaint},
  PropertyDefinition{PropertyId::kMode, "mode", PropertyDomain::kProps, PropertyValueType::kImageMode, UpdateScope::kPaint},
  PropertyDefinition{PropertyId::kPlaceholder, "placeholder", PropertyDomain::kProps, PropertyValueType::kString, UpdateScope::kPaint},
  PropertyDefinition{PropertyId::kHeight, "height", PropertyDomain::kStyle, PropertyValueType::kDimension, UpdateScope::kLayout},
  PropertyDefinition{PropertyId::kWidth, "width", PropertyDomain::kStyle, PropertyValueType::kDimension, UpdateScope::kLayout},
  PropertyDefinition{PropertyId::kMinHeight, "minHeight", PropertyDomain::kStyle, PropertyValueType::kLength, UpdateScope::kLayout},
  PropertyDefinition{PropertyId::kMinWidth, "minWidth", PropertyDomain::kStyle, PropertyValueType::kLength, UpdateScope::kLayout},
  PropertyDefinition{PropertyId::kMaxHeight, "maxHeight", PropertyDomain::kStyle, PropertyValueType::kLength, UpdateScope::kLayout},
  PropertyDefinition{PropertyId::kMaxWidth, "maxWidth", PropertyDomain::kStyle, PropertyValueType::kLength, UpdateScope::kLayout},
  PropertyDefinition{PropertyId::kGap, "gap", PropertyDomain::kStyle, PropertyValueType::kLength, UpdateScope::kLayout},
  PropertyDefinition{PropertyId::kPadding, "padding", PropertyDomain::kStyle, PropertyValueType::kLength, UpdateScope::kLayout},
  PropertyDefinition{PropertyId::kFlexGrow, "flexGrow", PropertyDomain::kStyle, PropertyValueType::kLength, UpdateScope::kLayout},
  PropertyDefinition{PropertyId::kFlexShrink, "flexShrink", PropertyDomain::kStyle, PropertyValueType::kLength, UpdateScope::kLayout},
  PropertyDefinition{PropertyId::kFontSize, "fontSize", PropertyDomain::kStyle, PropertyValueType::kFontSize, UpdateScope::kMeasure},
  PropertyDefinition{PropertyId::kFontWeight, "fontWeight", PropertyDomain::kStyle, PropertyValueType::kFontWeight, UpdateScope::kMeasure},
  PropertyDefinition{PropertyId::kMaxLines, "maxLines", PropertyDomain::kStyle, PropertyValueType::kMaxLines, UpdateScope::kMeasure},
  PropertyDefinition{PropertyId::kAspectRatio, "aspectRatio", PropertyDomain::kStyle, PropertyValueType::kAspectRatio, UpdateScope::kLayout},
  PropertyDefinition{PropertyId::kBackgroundColor, "backgroundColor", PropertyDomain::kStyle, PropertyValueType::kColor, UpdateScope::kPaint},
  PropertyDefinition{PropertyId::kColor, "color", PropertyDomain::kStyle, PropertyValueType::kColor, UpdateScope::kPaint},
  PropertyDefinition{PropertyId::kTextAlign, "textAlign", PropertyDomain::kStyle, PropertyValueType::kTextAlign, UpdateScope::kPaint},
  PropertyDefinition{PropertyId::kLineHeight, "lineHeight", PropertyDomain::kStyle, PropertyValueType::kLineHeight, UpdateScope::kMeasure},
  PropertyDefinition{PropertyId::kLetterSpacing, "letterSpacing", PropertyDomain::kStyle, PropertyValueType::kLetterSpacing, UpdateScope::kMeasure},
};
bool Supports(ComponentType component, PropertyId property) {
  switch (property) {
    case PropertyId::kText: return component == ComponentType::kText || component == ComponentType::kButton;
    case PropertyId::kDisabled: return component == ComponentType::kButton;
    case PropertyId::kItems: return component == ComponentType::kList;
    case PropertyId::kUrl: case PropertyId::kDescription: case PropertyId::kFit:
    case PropertyId::kSrc: case PropertyId::kMode: case PropertyId::kPlaceholder:
      return component == ComponentType::kImage;
    case PropertyId::kBackgroundColor:
      return component == ComponentType::kView || component == ComponentType::kRow || component == ComponentType::kColumn;
    case PropertyId::kColor: case PropertyId::kTextAlign: case PropertyId::kLineHeight: case PropertyId::kLetterSpacing:
      return component == ComponentType::kText;
    case PropertyId::kFontSize: case PropertyId::kFontWeight: case PropertyId::kMaxLines:
      return component == ComponentType::kText || component == ComponentType::kButton;
    default: return true;
  }
}
}
const ComponentDefinition* FindComponent(std::string_view name) {
  for (const auto& definition : components) if (definition.name == name) return &definition;
  return nullptr;
}
std::string_view ComponentName(ComponentType type) {
  for (const auto& definition : components) if (definition.type == type) return definition.name;
  return {};
}
const EventDefinition* FindEvent(ComponentType component, std::string_view name) {
  static constexpr EventDefinition press{"press", EventPayloadType::kObject};
  static constexpr EventDefinition load{"load", EventPayloadType::kObject};
  static constexpr EventDefinition error{"error", EventPayloadType::kObject};
  if (component == ComponentType::kImage) {
    if (name == load.name) return &load;
    if (name == error.name) return &error;
  }
  if (name != press.name) return nullptr;
  for (const auto& definition : components)
    if (definition.type == component && definition.support == ComponentSupport::kImplemented) return &press;
  return nullptr;
}
const PropertyDefinition* FindProperty(ComponentType component, PropertyDomain domain, std::string_view name) {
  for (const auto& definition : components)
    if (definition.type == component && definition.support == ComponentSupport::kPlaceholder) return nullptr;
  for (const auto& property : properties)
    if (property.domain == domain && property.name == name && Supports(component, property.id)) return &property;
  return nullptr;
}
bool ValidateProperty(const PropertyDefinition& property, const Value& value, std::string* error) {
  auto reject = [&](std::string message) { if (error) *error = std::move(message); return false; };
  switch (property.type) {
    case PropertyValueType::kString: return std::get_if<std::string>(&value.storage()) != nullptr || reject("must be string");
    case PropertyValueType::kColor: {
      auto color = std::get_if<std::string>(&value.storage());
      if (!color || color->size() != 7 || (*color)[0] != '#') return reject("must be #RRGGBB");
      for (size_t i = 1; i < color->size(); ++i)
        if (!std::isxdigit(static_cast<unsigned char>((*color)[i]))) return reject("must be #RRGGBB");
      return true;
    }
    case PropertyValueType::kImageMode: {
      auto mode = std::get_if<std::string>(&value.storage());
      return (mode && (*mode == "scaleToFill" || *mode == "aspectFit" || *mode == "aspectFill" || *mode == "center")) ||
             reject("must be scaleToFill, aspectFit, aspectFill or center");
    }
    case PropertyValueType::kImageFit: {
      auto fit = std::get_if<std::string>(&value.storage());
      return (fit && (*fit == "fill" || *fit == "contain" || *fit == "cover" || *fit == "none" || *fit == "scaleDown")) ||
             reject("must be fill, contain, cover, none or scaleDown");
    }
    case PropertyValueType::kTextAlign: {
      auto align = std::get_if<std::string>(&value.storage());
      return (align && (*align == "left" || *align == "center" || *align == "right")) || reject("must be left, center or right");
    }
    case PropertyValueType::kBoolean: return std::get_if<bool>(&value.storage()) != nullptr || reject("must be boolean");
    case PropertyValueType::kArray: return std::get_if<Value::Array>(&value.storage()) != nullptr || reject("must be array");
    case PropertyValueType::kDimension: {
      if (auto keyword = std::get_if<std::string>(&value.storage()))
        return *keyword == "auto" || reject("must be number in [0,10000] or auto");
      break;
    }
    default: break;
  }
  auto number = std::get_if<double>(&value.storage());
  if (!number || !std::isfinite(*number) ||
      (property.type == PropertyValueType::kLetterSpacing ? (*number < -20 || *number > 100) : (*number < 0 || *number > 10000)))
    return reject(property.type == PropertyValueType::kLetterSpacing ? "must be number in [-20,100]" : "must be number in [0,10000]");
  if (property.type == PropertyValueType::kLineHeight && *number > 512) return reject("must be number in [0,512]");
  if (property.type == PropertyValueType::kAspectRatio && *number == 0) return reject("must be positive");
  if (property.type == PropertyValueType::kFontSize && (*number < 1 || *number > 256)) return reject("must be number in [1,256]");
  if (property.type == PropertyValueType::kFontWeight &&
      (*number < 100 || *number > 900 || std::fmod(*number, 100) != 0)) return reject("must be 100, 200, ..., 900");
  if (property.type == PropertyValueType::kMaxLines && (*number != std::floor(*number) || *number > 100)) return reject("must be integer in [0,100]");
  return true;
}
void ApplyLayoutProperty(PropertyId property, float value, LayoutStyle* style) {
  switch (property) {
    case PropertyId::kHeight: style->height = value; break;
    case PropertyId::kWidth: style->width = value; break;
    case PropertyId::kMinHeight: style->min_height = value; break;
    case PropertyId::kMinWidth: style->min_width = value; break;
    case PropertyId::kMaxHeight: style->max_height = value; break;
    case PropertyId::kMaxWidth: style->max_width = value; break;
    case PropertyId::kGap: style->gap = value; break;
    case PropertyId::kPadding: style->padding = value; break;
    case PropertyId::kFlexGrow: style->flex_grow = value; break;
    case PropertyId::kFlexShrink: style->flex_shrink = value; break;
    case PropertyId::kAspectRatio: style->aspect_ratio = value; break;
    default: break;
  }
}
void ApplyDimensionProperty(PropertyId property, const Value& value, LayoutStyle* style) {
  const auto* number = std::get_if<double>(&value.storage());
  const auto dimension = number ? std::optional<float>(static_cast<float>(*number)) : std::nullopt;
  if (property == PropertyId::kWidth) style->width = dimension;
  else if (property == PropertyId::kHeight) style->height = dimension;
}
bool AffectsLayout(UpdateScope scope) { return scope == UpdateScope::kLayout || scope == UpdateScope::kMeasure || scope == UpdateScope::kStructure; }
}  // namespace templatex
