#ifndef TEMPLATEX_CORE_RENDERER_UI_WRAPPER_LAYOUT_LAYOUT_SNAPSHOT_JSON_H_
#define TEMPLATEX_CORE_RENDERER_UI_WRAPPER_LAYOUT_LAYOUT_SNAPSHOT_JSON_H_

#include "core/renderer/ui_wrapper/layout/view_flattener.h"

namespace templatex {
std::string EncodeLayoutSnapshot(const painting::LayoutNodes& nodes, const LayoutResult& layout,
                                 uint64_t data_revision);
std::string EncodeLegacyTextMeasureRequest(const ElementData& data);
std::string EncodeRichSpansJson(const ElementData& data);
std::string EncodeLayoutError(std::string_view message);
}  // namespace templatex

#endif  // TEMPLATEX_CORE_RENDERER_UI_WRAPPER_LAYOUT_LAYOUT_SNAPSHOT_JSON_H_
