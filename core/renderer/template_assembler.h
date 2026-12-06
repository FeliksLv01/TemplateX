#ifndef TEMPLATEX_CORE_RENDERER_TEMPLATE_ASSEMBLER_H_
#define TEMPLATEX_CORE_RENDERER_TEMPLATE_ASSEMBLER_H_

#include <functional>
#include <memory>
#include <string>
#include <string_view>

#include "core/layout/text_measure.h"
#include "core/renderer/dom/element_manager.h"
#ifndef TEMPLATEX_NO_YOGA
#include "core/renderer/ui_wrapper/layout/layout_context.h"
#endif

namespace templatex {
// A live UI template instance with separately owned template and JSON data.
class TemplateAssembler final {
 public:
#ifndef TEMPLATEX_NO_YOGA
  using RenderCache = LayoutContext;
#endif
  TemplateAssembler();
  ~TemplateAssembler();
  // Register an instance-local business component before loading a template.
  // Manifest: {"name":"BusinessBadge","props":{"label":"string"}}.
  std::string RegisterComponent(std::string_view manifest);
  std::string Load(std::string_view json);
  std::string Load(std::string_view json, size_t initial_root_list_count);
  std::string LoadBinary(std::string_view bytes, std::string_view data_json,
                         size_t initial_root_list_count = 0);
  std::string UpdateData(std::string_view patch);
  std::string ApplyListEdit(std::string_view patch);
  // Host-resolved, read-only color/font environment, independent of business data.
  std::string UpdateTheme(std::string_view snapshot);
  // Materialize a bounded visible window plus a small adjacent preload range.
  std::string SetListWindow(std::string_view list_id, size_t first, size_t count);
  // Success returns an actions envelope, or "{}" if empty. Shell supplies host_actions
  // to receive the envelope separately from the normal operation status.
  std::string Dispatch(std::string_view handle, std::string_view payload = "{}",
                       std::string* host_actions = nullptr);
  // Resolved, typed component tree for a host layout engine (e.g. browser Flexbox).
  std::string RenderTree() const;
  // Engine-thread diagnostics only. Pointers expire when the node is removed.
  const Element* FindElement(std::string_view id) const;
  ElementManager::Statistics NodeStatistics() const;
  // Binding evaluations (expressions and direct tokens) since the last successful Load, including
  // failures.
  size_t BindingEvaluations() const;
  // One ordered consumer per instance. Debug snapshots do not drain this stream.
  MutationBatch TakeMutations();
#ifndef TEMPLATEX_NO_YOGA
  std::string Render(float width, TextMeasureCallback measure = nullptr, void* context = nullptr);
  std::string RenderTyped(float width, TXTypedTextMeasurer measure, void* context);
  // Transfers owned operations, not an Element tree. Tasks execute once, FIFO,
  // on the same RenderCache without accessing the instance or expression ASTs.
  // Do not discard prepared tasks while continuing that instance's render stream.
  using RenderTask = std::function<std::string(TextMeasureCallback, void*, RenderCache&)>;
  RenderTask PrepareRender(float width, bool emit_snapshot = true);
  RenderTask PrepareRender(float width, bool emit_snapshot, TXTypedTextMeasurer typed);
#endif
 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}  // namespace templatex

#endif  // TEMPLATEX_CORE_RENDERER_TEMPLATE_ASSEMBLER_H_
