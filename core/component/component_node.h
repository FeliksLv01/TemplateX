#ifndef TEMPLATEX_CORE_COMPONENT_COMPONENT_NODE_H_
#define TEMPLATEX_CORE_COMPONENT_COMPONENT_NODE_H_

#include <optional>
#include <functional>
#include <string>
#include <vector>

namespace templatex {

enum class MeasureMode { kUndefined = 0, kExactly = 1, kAtMost = 2 };
struct MeasuredSize { float width; float height; };
using MeasureFunction = std::function<MeasuredSize(float, MeasureMode, float, MeasureMode)>;

enum class FlexDirection {
  kColumn,
  kRow,
};

struct LayoutStyle final {
  std::optional<float> width;
  std::optional<float> height;
  std::optional<float> min_width;
  std::optional<float> min_height;
  std::optional<float> max_width;
  std::optional<float> max_height;
  float flex_grow = 0.0F;
  float flex_shrink = 1.0F;
  FlexDirection flex_direction = FlexDirection::kColumn;
  float padding = 0.0F;
  float gap = 0.0F;
};

struct ComponentNode final {
  std::string id;
  std::string type;
  LayoutStyle layout;
  MeasureFunction measure;
  std::vector<ComponentNode> children;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_COMPONENT_COMPONENT_NODE_H_
