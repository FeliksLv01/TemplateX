#ifndef TEMPLATEX_CORE_LAYOUT_LAYOUT_ENGINE_H_
#define TEMPLATEX_CORE_LAYOUT_LAYOUT_ENGINE_H_

#include <string_view>

#include "core/base/status.h"
#include "core/component/component_node.h"
#include "core/layout/layout_types.h"

namespace templatex {

class LayoutEngine {
 public:
  virtual ~LayoutEngine() = default;
  virtual Status Layout(const ComponentNode& root, Size constraint, LayoutResult* result) = 0;
  virtual void DestroyNode(std::string_view id) = 0;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_LAYOUT_LAYOUT_ENGINE_H_
