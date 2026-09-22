#ifndef TEMPLATEX_CORE_RENDERER_RENDER_BATCH_H_
#define TEMPLATEX_CORE_RENDERER_RENDER_BATCH_H_

#include <cstdint>

#include "core/diff/mutation.h"

namespace templatex {

struct RenderBatch final {
  uint64_t revision = 0;
  MutationBatch mutations;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_RENDERER_RENDER_BATCH_H_
