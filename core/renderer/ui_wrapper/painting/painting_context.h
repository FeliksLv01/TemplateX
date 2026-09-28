#pragma once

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
}
