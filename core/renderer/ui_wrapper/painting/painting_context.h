#ifndef TEMPLATEX_CORE_RENDERER_UI_WRAPPER_PAINTING_PAINTING_CONTEXT_H_
#define TEMPLATEX_CORE_RENDERER_UI_WRAPPER_PAINTING_PAINTING_CONTEXT_H_

#include <memory>

#include "core/renderer/renderer.h"

namespace templatex {
// UI-runner owner. One platform renderer consumes the ordered typed stream.
// An apply failure is terminal; no later delta may target partially changed UI.
class PaintingContext final {
 public:
  explicit PaintingContext(std::shared_ptr<Renderer> renderer) : renderer_(std::move(renderer)) {}

  Status Apply(const RenderBatch& batch);

  void Close() { renderer_.reset(); }

 private:
  std::shared_ptr<Renderer> renderer_;
};
}  // namespace templatex

#endif  // TEMPLATEX_CORE_RENDERER_UI_WRAPPER_PAINTING_PAINTING_CONTEXT_H_
