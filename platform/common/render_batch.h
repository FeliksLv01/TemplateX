#ifndef TEMPLATEX_PLATFORM_COMMON_RENDER_BATCH_H_
#define TEMPLATEX_PLATFORM_COMMON_RENDER_BATCH_H_
#include <string>

#include "core/renderer/render_batch.h"

namespace templatex {
// Platform boundary encoding of ordered operations, never a tree snapshot.
std::string EncodeRenderBatch(const RenderBatch& batch);
}  // namespace templatex

#endif  // TEMPLATEX_PLATFORM_COMMON_RENDER_BATCH_H_
