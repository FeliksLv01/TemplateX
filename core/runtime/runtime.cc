#include "core/runtime/runtime.h"

#include <utility>

namespace templatex {

LayoutRuntime::LayoutRuntime(std::unique_ptr<LayoutEngine> layout_engine)
    : layout_engine_(std::move(layout_engine)) {}

Status LayoutRuntime::ComputeLayout(const ComponentNode& root, Size constraint,
                              LayoutResult* result) const {
  if (layout_engine_ == nullptr) {
    return Status::FailedPrecondition("layout engine is not configured");
  }
  return layout_engine_->Layout(root, constraint, result);
}

}  // namespace templatex
