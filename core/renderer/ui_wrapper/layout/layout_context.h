#pragma once

#include <memory>
#include <string>

#include "core/diff/mutation.h"
#include "core/base/status.h"
#include "core/document/text_measure.h"
#include "core/layout/layout_types.h"

namespace templatex {
class Engine;

// Layout-runner owner. Messages contain values, never Engine Element pointers.
class LayoutContext final {
 public:
  LayoutContext();
  ~LayoutContext();
  Status Apply(const MutationBatch& mutations);
  std::string Render(float width, TextMeasureCallback measure, void* context, uint64_t data_revision);

  std::unique_ptr<Engine> engine;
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
