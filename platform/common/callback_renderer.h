#ifndef TEMPLATEX_PLATFORM_COMMON_CALLBACK_RENDERER_H_
#define TEMPLATEX_PLATFORM_COMMON_CALLBACK_RENDERER_H_

#include <functional>

#include "core/renderer/renderer.h"

namespace templatex {
// Language-boundary implementation of Renderer; payload encoding stays here,
// outside the shared painting/queue logic.
class CallbackRenderer final : public Renderer {
 public:
  explicit CallbackRenderer(std::function<Status(const RenderBatch&)> apply)
      : apply_(std::move(apply)) {}

  Status Apply(const RenderBatch& batch) override { return apply_(batch); }

 private:
  std::function<Status(const RenderBatch&)> apply_;
};
}  // namespace templatex

#endif  // TEMPLATEX_PLATFORM_COMMON_CALLBACK_RENDERER_H_
