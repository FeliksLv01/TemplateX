#include "core/public/templatex_engine.h"

#include <utility>

#include "core/layout/yoga/yoga_layout_engine.h"

namespace templatex {

void Engine::DestroyLayoutNode(std::string_view id) { runtime_->DestroyNode(id); }

Engine::Engine(std::unique_ptr<LayoutRuntime> runtime) : runtime_(std::move(runtime)) {}

std::unique_ptr<Engine> Engine::Create() {
  auto layout_engine = std::make_unique<YogaLayoutEngine>();
  return std::unique_ptr<Engine>(
      new Engine(std::make_unique<LayoutRuntime>(std::move(layout_engine))));
}

Status Engine::Layout(const ComponentNode& root, Size constraint, LayoutResult* result) {
  return runtime_->ComputeLayout(root, constraint, result);
}

}  // namespace templatex
