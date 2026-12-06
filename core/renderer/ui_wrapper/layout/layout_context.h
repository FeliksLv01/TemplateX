#ifndef TEMPLATEX_CORE_RENDERER_UI_WRAPPER_LAYOUT_LAYOUT_CONTEXT_H_
#define TEMPLATEX_CORE_RENDERER_UI_WRAPPER_LAYOUT_LAYOUT_CONTEXT_H_

#include <memory>
#include <string>

#include "core/base/status.h"
#include "core/diff/mutation.h"
#include "core/layout/layout_types.h"
#include "core/layout/text_measure.h"
#include "core/renderer/render_batch.h"

namespace templatex {
class YogaLayoutEngine;

// Layout-runner owner. Messages contain values, never Engine Element pointers.
class LayoutContext final {
 public:
  // Snapshot-only callers need no retained painting journal. Shell enables it.
  explicit LayoutContext(bool collect_painting_operations = false);
  ~LayoutContext();
  Status Apply(const MutationBatch& mutations);
  std::string Render(float width, TextMeasureCallback measure, void* context,
                     uint64_t data_revision, bool emit_snapshot = true);
  std::string Render(float width, TextMeasureCallback measure, void* context,
                     uint64_t data_revision, bool emit_snapshot, TXTypedTextMeasurer typed);
  // Drain after successful layout; failed layout retains operations for retry.
  RenderBatch TakeRenderBatch();

  std::unique_ptr<YogaLayoutEngine> engine;
  TextMeasureCallback measure = nullptr;
  void* measure_context = nullptr;
  LayoutResult layout;
  float width = 0;
  bool layout_valid = false;
  size_t layout_requests = 0;
  size_t prepared_layout_nodes = 0;
  size_t applied_mutations = 0;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}  // namespace templatex

#endif  // TEMPLATEX_CORE_RENDERER_UI_WRAPPER_LAYOUT_LAYOUT_CONTEXT_H_
