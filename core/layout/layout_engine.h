#ifndef TEMPLATEX_CORE_LAYOUT_LAYOUT_ENGINE_H_
#define TEMPLATEX_CORE_LAYOUT_LAYOUT_ENGINE_H_

#include "core/base/status.h"
#include "core/component/component_node.h"
#include "core/layout/layout_types.h"

namespace templatex {

class LayoutEngine {
 public:
  virtual ~LayoutEngine() = default;
  virtual Status Layout(const ComponentNode& root, Size constraint, LayoutResult* result) const = 0;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_LAYOUT_LAYOUT_ENGINE_H_
