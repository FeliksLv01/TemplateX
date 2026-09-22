#ifndef TEMPLATEX_CORE_LAYOUT_YOGA_YOGA_LAYOUT_ENGINE_H_
#define TEMPLATEX_CORE_LAYOUT_YOGA_YOGA_LAYOUT_ENGINE_H_

#include "core/layout/layout_engine.h"

namespace templatex {

class YogaLayoutEngine final : public LayoutEngine {
 public:
  Status Layout(const ComponentNode& root, Size constraint, LayoutResult* result) const override;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_LAYOUT_YOGA_YOGA_LAYOUT_ENGINE_H_
