#include "core/renderer/ui_wrapper/painting/painting_context.h"

namespace templatex {
Status PaintingContext::Apply(const RenderBatch& batch) {
  auto renderer = renderer_;  // Host code may close the context during Apply.
  if (!renderer) {
    return Status::FailedPrecondition("renderer is closed");
  }
  try {
    auto status = renderer->Apply(batch);
    if (!status.ok()) {
      Close();
    }
    return status;
  } catch (...) {
    Close();
    return Status::Internal("renderer callback failed");
  }
}
}  // namespace templatex
