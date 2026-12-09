#ifndef TEMPLATEX_CORE_COMPONENT_COMPONENT_NODE_H_
#define TEMPLATEX_CORE_COMPONENT_COMPONENT_NODE_H_

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/base/string_enum.h"

namespace templatex {

enum class ComponentType : uint8_t {
#include "core/component/generated_component_types.inc"
};

// Closed property vocabularies generated from catalog/shared/types.ts.
#include "core/component/generated_enums.inc"

enum class MeasureMode { kUndefined = 0, kExactly = 1, kAtMost = 2 };

struct MeasuredSize {
  float width;
  float height;
};

using MeasureFunction = std::function<MeasuredSize(float, MeasureMode, float, MeasureMode)>;

enum class FlexDirection {
  kColumn,
  kRow,
};

template <>
struct EnumNames<FlexDirection> {
  static constexpr std::array<std::string_view, 2> kNames = {"column", "row"};
};

struct LayoutStyle final {
  std::optional<float> width;
  std::optional<float> height;
  std::optional<float> min_width;
  std::optional<float> min_height;
  std::optional<float> max_width;
  std::optional<float> max_height;
  bool scroll_container = false;
  bool display_none = false;
  bool absolute = false;
  std::array<std::optional<float>, 4> inset;
  float flex_grow = 0.0F;
  float flex_shrink = 1.0F;
  FlexDirection flex_direction = FlexDirection::kColumn;
  float padding = 0.0F;
  float gap = 0.0F;
  std::array<float, 4> border = {0, 0, 0, 0};
  std::optional<float> aspect_ratio;
  bool operator==(const LayoutStyle&) const = default;
};

struct ComponentNode final {
  std::string id;
  ComponentType type = ComponentType::kView;
  LayoutStyle layout;
  MeasureFunction measure;
  std::vector<ComponentNode> children;
  // Owned measurement input. Without it, opaque callbacks invalidate on every
  // synchronization. Equal input assumes the same measurement environment.
  std::optional<std::string> measure_input;
  std::string custom_type;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_COMPONENT_COMPONENT_NODE_H_
