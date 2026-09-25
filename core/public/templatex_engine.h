#ifndef TEMPLATEX_CORE_PUBLIC_TEMPLATEX_ENGINE_H_
#define TEMPLATEX_CORE_PUBLIC_TEMPLATEX_ENGINE_H_

#include <memory>

#include "core/runtime/runtime.h"

namespace templatex {

class Engine final {
 public:
  static std::unique_ptr<Engine> Create();

  Status Layout(const ComponentNode& root, Size constraint, LayoutResult* result);
  void DestroyLayoutNode(std::string_view id);

 private:
  explicit Engine(std::unique_ptr<LayoutRuntime> runtime);
  std::unique_ptr<LayoutRuntime> runtime_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_PUBLIC_TEMPLATEX_ENGINE_H_
