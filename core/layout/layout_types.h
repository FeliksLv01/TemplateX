#ifndef TEMPLATEX_CORE_LAYOUT_LAYOUT_TYPES_H_
#define TEMPLATEX_CORE_LAYOUT_LAYOUT_TYPES_H_

#include <string>
#include <vector>

namespace templatex {

struct Size final {
  float width = 0.0F;
  float height = 0.0F;
};

struct Rect final {
  float x = 0.0F;
  float y = 0.0F;
  float width = 0.0F;
  float height = 0.0F;
};

struct LayoutFrame final {
  std::string component_id;
  Rect frame;
};

struct LayoutResult final {
  std::vector<LayoutFrame> frames;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_LAYOUT_LAYOUT_TYPES_H_
