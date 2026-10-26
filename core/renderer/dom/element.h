#pragma once

#include <array>
#include <memory>
#include <string>
#include <vector>

#include "core/base/status.h"
#include "core/component/component_node.h"
#include "core/component/property_catalog.h"
#include "core/value/value.h"

namespace templatex {

// Resolved values owned by a node, never pointers into the input JSON.
struct ElementData {
  ComponentType type = ComponentType::kView;
  LayoutStyle layout;
  std::string text, action, load_action, error_action, url, description, fit = "fill", placeholder;
  std::string background_color, color, text_align = "left";
  std::string overflow = "hidden";
  double opacity = 1;
  std::optional<Value> border_radius;
  std::optional<Value> box_shadow;
  std::array<std::optional<Value>, 4> corner_radius;
  std::optional<Value> border_width, border_color, border_style;
  std::array<std::optional<Value>, 4> side_border_width, side_border_color, side_border_style;
  std::optional<BorderShorthand> border_shorthand;
  std::array<std::optional<BorderShorthand>, 4> side_border_shorthand;
  bool checked = false, indeterminate = false;
  std::string shape = "circle", change_action;
  std::string checked_color = "#3077F1", unchecked_border_color = "#CCCCCC";
  std::string checkmark_color = "#FFFFFF", disabled_fill_color = "#F2F2F2";
  std::string value, input_action;
  bool read_only = false;
  bool disabled = false;
  bool virtual_list = false;
  std::string list_orientation = "vertical";
  bool scroll_bar_enable = true;
  Value::Array list_items;
  float font_size = 15;
  float line_height = 0, letter_spacing = 0;
  int font_weight = 400;
  int max_lines = 0;
  std::string custom_type;
  Value::Object custom_props;
  bool operator==(const ElementData&) const = default;
  Value::Object Props() const;
  Value::Object Style() const;
  Value::Object BorderStyles() const;
  Status ApplyProperty(PropertyDomain domain, std::string_view name,
                       const std::optional<Value>& value);
  void RecalculateBorder();
};

// Engine-thread object. Children retain their nodes; the parent is non-owning.
// ElementManager coordinates replacement/moves so retained nodes keep identity.
struct Element final : ElementData {
  ~Element();
  std::string id;
  Element* parent = nullptr;
  std::vector<std::shared_ptr<Element>> children;

  std::shared_ptr<Element> Clone() const;

  // Only validated resolved values enter here. Equal normalized values do not
  // dirty the node; property scope comes from the existing component catalog.
  void UpdateResolvedData(ElementData data);
  void MarkDirty(UpdateScope scope);
  bool IsDirty(UpdateScope scope) const;
  bool NeedsLayout() const { return subtree_needs_layout_; }
  void ClearDirty();

 private:
  uint8_t dirty_ = static_cast<uint8_t>(UpdateScope::kStructure);
  bool subtree_needs_layout_ = true;
};

}  // namespace templatex
