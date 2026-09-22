#ifndef TEMPLATEX_CORE_RENDERER_RENDERER_H_
#define TEMPLATEX_CORE_RENDERER_RENDERER_H_

#include "core/base/status.h"
#include "core/renderer/render_batch.h"

namespace templatex {

class Renderer {
 public:
  virtual ~Renderer() = default;
  virtual Status Apply(const RenderBatch& batch) = 0;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_RENDERER_RENDERER_H_
