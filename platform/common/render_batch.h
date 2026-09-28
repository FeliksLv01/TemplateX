#pragma once
#include <string>
#include "core/renderer/render_batch.h"

namespace templatex {
// Platform boundary encoding of ordered operations, never a tree snapshot.
std::string EncodeRenderBatch(const RenderBatch& batch);
}
