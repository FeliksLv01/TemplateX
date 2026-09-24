#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <functional>
#include "core/document/text_measure.h"
#include "core/renderer/dom/element_manager.h"
#ifndef TEMPLATEX_NO_YOGA
#include "core/runtime/runtime.h"
#endif

namespace templatex {
class Engine;
// A versioned DSL document instance with separately owned template and JSON data.
class TemplateDocument final {
 public:
#ifndef TEMPLATEX_NO_YOGA
  // Created, accessed and destroyed on the layout runner, or synchronous caller.
  struct RenderCache {
    RenderCache();
    ~RenderCache();
    std::unique_ptr<Engine> engine;
    TextMeasureCallback measure = nullptr;
    void* measure_context = nullptr;
    LayoutResult layout;
    float width = 0;
    bool layout_valid = false;
    // Actual work counters, not state versions or a rendering protocol.
    size_t layout_requests = 0;
    size_t prepared_layout_nodes = 0;
  };
#endif
  TemplateDocument();
  ~TemplateDocument();
  // Register an instance-local business component before loading a template.
  // Manifest: {"name":"BusinessBadge","props":{"label":"string"}}.
  std::string RegisterComponent(std::string_view manifest);
  std::string Load(std::string_view json);
  std::string UpdateData(std::string_view patch);
  std::string Dispatch(std::string_view handle, std::string_view payload = "{}");
  // Resolved, typed component tree for a host layout engine (e.g. browser Flexbox).
  std::string RenderTree() const;
  // Engine-thread diagnostics only. Pointers expire when the node is removed.
  const Element* FindElement(std::string_view id) const;
  ElementManager::Statistics NodeStatistics() const;
#ifndef TEMPLATEX_NO_YOGA
  std::string Render(float width, TextMeasureCallback measure = nullptr, void* context = nullptr);
  // Copies resolved values on the engine runner; the task owns its snapshot and
  // can run later on a layout runner without accessing the document or expression ASTs.
  // Tasks transfer dirty work and must execute FIFO on the same RenderCache.
  // Do not discard prepared tasks while continuing that document's render stream.
  using RenderTask = std::function<std::string(TextMeasureCallback, void*, RenderCache&)>;
  RenderTask PrepareRender(float width);
#endif
 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}
