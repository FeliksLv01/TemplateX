#ifndef TEMPLATEX_CORE_LAYOUT_YOGA_YOGA_LAYOUT_ENGINE_H_
#define TEMPLATEX_CORE_LAYOUT_YOGA_YOGA_LAYOUT_ENGINE_H_

#include <memory>

#include "core/layout/layout_engine.h"
#include "core/layout/text_measure.h"

namespace templatex {

struct TextMeasureInput {
  std::string text;
  float font_size;
  int32_t font_weight;
  int32_t max_lines;
  uint8_t text_align;
  float line_height;
  float letter_spacing;
  bool rich = false;
  bool operator==(const TextMeasureInput&) const = default;
};

// Construct host adapters in the exception-enabled Yoga measurement trampoline translation unit.
MeasureFunction MakeTextMeasureFunction(TXTypedTextMeasurer typed, void* context,
                                        std::shared_ptr<const TextMeasureInput> text_input);
MeasureFunction MakeTextMeasureFunction(TextMeasureCallback callback, void* context,
                                        std::string request);

class YogaLayoutEngine final : public LayoutEngine {
 public:
  struct Statistics {
    size_t created = 0;
    size_t removed = 0;
    size_t measurements = 0;
    size_t layouts = 0;
  };

  YogaLayoutEngine();
  ~YogaLayoutEngine() override;
  Status Layout(const ComponentNode& root, Size constraint, LayoutResult* result) override;
  // LayoutContext validates transactions before applying these sparse changes.
  Status UpdateNode(const ComponentNode& node);
  Status UpdateNode(const ComponentNode& node, std::shared_ptr<const TextMeasureInput> text_input);
  Status InsertChild(std::string_view parent, std::string_view child, size_t index);
  Status RemoveChild(std::string_view parent, std::string_view child);
  Status Layout(std::string_view root, Size constraint, LayoutResult* result);
  void DestroyNode(std::string_view id) override;
  Statistics statistics() const;

 private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_LAYOUT_YOGA_YOGA_LAYOUT_ENGINE_H_
