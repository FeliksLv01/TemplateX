#ifndef TEMPLATEX_CORE_RUNTIME_RUNTIME_H_
#define TEMPLATEX_CORE_RUNTIME_RUNTIME_H_

#include <memory>

#include "core/layout/layout_engine.h"

namespace templatex {

class LayoutRuntime final {
 public:
  explicit LayoutRuntime(std::unique_ptr<LayoutEngine> layout_engine);

  Status ComputeLayout(const ComponentNode& root, Size constraint, LayoutResult* result);
  void DestroyNode(std::string_view id);

 private:
  std::unique_ptr<LayoutEngine> layout_engine_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_RUNTIME_RUNTIME_H_
