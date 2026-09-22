#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <functional>
#include "core/document/text_measure.h"

namespace templatex {
// A bounded demo template runtime. Each instance owns its data and revision.
class Card final {
 public:
  Card();
  ~Card();
  std::string Load(std::string_view json);
  std::string UpdateData(std::string_view patch);
  std::string Dispatch(std::string_view handle, std::string_view payload = "{}");
  std::string Render(float width, TextMeasureCallback measure = nullptr, void* context = nullptr);
  // Copies resolved values on the engine runner; the task owns its snapshot and
  // can run later on a layout runner without accessing Card or expression ASTs.
  using RenderTask = std::function<std::string(TextMeasureCallback, void*)>;
  RenderTask PrepareRender(float width);
 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
}
