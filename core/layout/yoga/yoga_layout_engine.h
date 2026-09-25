#ifndef TEMPLATEX_CORE_LAYOUT_YOGA_YOGA_LAYOUT_ENGINE_H_
#define TEMPLATEX_CORE_LAYOUT_YOGA_YOGA_LAYOUT_ENGINE_H_

#include "core/layout/layout_engine.h"
#include <memory>

namespace templatex {

class YogaLayoutEngine final : public LayoutEngine {
 public:
  struct Statistics {
    size_t created = 0, removed = 0, measurements = 0, layouts = 0;
  };
  YogaLayoutEngine();
  ~YogaLayoutEngine() override;
  Status Layout(const ComponentNode& root, Size constraint, LayoutResult* result) override;
  void DestroyNode(std::string_view id) override;
  Statistics statistics() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_LAYOUT_YOGA_YOGA_LAYOUT_ENGINE_H_
