#include "core/renderer/dom/element.h"

namespace templatex {

Element::~Element() {
  // A caller may retain a child after its owning tree is released. Clear only
  // links still pointing here; a child moved elsewhere belongs to its new parent.
  for (const auto& child : children) {
    if (child && child->parent == this) {
      child->parent = nullptr;
    }
  }
}

void Element::MarkDirty(UpdateScope scope) {
  dirty_ |= static_cast<uint8_t>(scope);
  if (AffectsLayout(scope)) {
    // Do not stop at an already-dirty node: it may have just moved below a new
    // parent whose ancestry has not seen this invalidation yet.
    for (auto* node = this; node; node = node->parent) {
      node->subtree_needs_layout_ = true;
    }
  }
}

bool Element::IsDirty(UpdateScope scope) const {
  return (dirty_ & static_cast<uint8_t>(scope)) != 0;
}

void Element::ClearDirty() {
  dirty_ = 0;
  subtree_needs_layout_ = false;
}

void Element::UpdateResolvedData(ElementData data) {
  if (static_cast<const ElementData&>(*this) == data) {
    return;
  }
  if (type != data.type || custom_type != data.custom_type) {
    MarkDirty(UpdateScope::kStructure);
    MarkDirty(UpdateScope::kPaint);
  }
  if (layout != data.layout) {
    MarkDirty(UpdateScope::kLayout);
  }
  auto property_changed = [&](bool changed, PropertyDomain domain, std::string_view name) {
    if (!changed) {
      return;
    }
    MarkDirty(UpdateScope::kPaint);
    if (const auto* property = FindProperty(data.type, domain, name)) {
      MarkDirty(property->scope);
    }
  };
  property_changed(scroll_bar_enable != data.scroll_bar_enable, PropertyDomain::kProps,
                   "scrollBarEnable");
  property_changed(opacity != data.opacity, PropertyDomain::kStyle, "opacity");
  if (data.type == ComponentType::kRichText) {
    property_changed(RichSpans() != data.RichSpans(), PropertyDomain::kProps, "spans");
  }
  property_changed(text != data.text, PropertyDomain::kProps, "text");
  property_changed(checked != data.checked, PropertyDomain::kProps, "checked");
  property_changed(indeterminate != data.indeterminate, PropertyDomain::kProps, "indeterminate");
  property_changed(shape != data.shape, PropertyDomain::kProps, "shape");
  property_changed(checked_color != data.checked_color, PropertyDomain::kStyle, "checkedColor");
  property_changed(unchecked_border_color != data.unchecked_border_color, PropertyDomain::kStyle,
                   "uncheckedBorderColor");
  property_changed(checkmark_color != data.checkmark_color, PropertyDomain::kStyle,
                   "checkmarkColor");
  property_changed(disabled_fill_color != data.disabled_fill_color, PropertyDomain::kStyle,
                   "disabledFillColor");
  property_changed(value != data.value, PropertyDomain::kProps, "value");
  property_changed(read_only != data.read_only, PropertyDomain::kProps, "readOnly");
  property_changed(disabled != data.disabled, PropertyDomain::kProps, "disabled");
  property_changed(url != data.url, PropertyDomain::kProps, "url");
  property_changed(description != data.description, PropertyDomain::kProps, "description");
  property_changed(fit != data.fit, PropertyDomain::kProps, "fit");
  property_changed(placeholder != data.placeholder, PropertyDomain::kProps, "placeholder");
  property_changed(background_color != data.background_color, PropertyDomain::kStyle,
                   "backgroundColor");
  property_changed(color != data.color, PropertyDomain::kStyle, "color");
  property_changed(text_align != data.text_align, PropertyDomain::kStyle, "textAlign");
  property_changed(line_height != data.line_height, PropertyDomain::kStyle, "lineHeight");
  property_changed(letter_spacing != data.letter_spacing, PropertyDomain::kStyle, "letterSpacing");
  property_changed(font_size != data.font_size, PropertyDomain::kStyle, "fontSize");
  property_changed(font_weight != data.font_weight, PropertyDomain::kStyle, "fontWeight");
  property_changed(max_lines != data.max_lines, PropertyDomain::kStyle, "maxLines");
  if (action != data.action || long_press_action != data.long_press_action ||
      load_action != data.load_action || error_action != data.error_action ||
      input_action != data.input_action || change_action != data.change_action) {
    MarkDirty(UpdateScope::kEvent);
  }
  if (overflow != data.overflow || border.Get().border_radius != data.border.Get().border_radius ||
      border.Get().corner_radius != data.border.Get().corner_radius ||
      border.Get().box_shadow != data.border.Get().box_shadow ||
      (border != data.border && BorderStyles() != data.BorderStyles()) ||
      custom_props != data.custom_props) {
    MarkDirty(UpdateScope::kPaint);
  }
  // Custom props are paint-only today: custom components have explicit sizing
  // and no custom measurement contract. Their layout style is checked above.
  static_cast<ElementData&>(*this) = std::move(data);
}

std::shared_ptr<Element> Element::Clone() const {
  auto result = std::make_shared<Element>();
  static_cast<ElementData&>(*result) = *this;
  result->id = id;
  result->dirty_ = dirty_;
  result->subtree_needs_layout_ = subtree_needs_layout_;
  result->children.reserve(children.size());
  for (const auto& child : children) {
    auto copy = child->Clone();
    copy->parent = result.get();
    result->children.push_back(std::move(copy));
  }
  return result;
}

}  // namespace templatex
