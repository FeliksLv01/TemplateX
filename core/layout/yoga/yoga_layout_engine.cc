#include "core/layout/yoga/yoga_layout_engine.h"

#include <cmath>
#include <memory>
#include <unordered_set>
#include <utility>

#include "third_party/yoga/templatex_yoga.h"

namespace templatex {
namespace {

struct YogaTreeDeleter final {
  void operator()(TemplateXYGNodeRef node) const {
    if (node != nullptr) {
      TemplateXYGNodeFreeRecursive(node);
    }
  }
};

using YogaTree = std::unique_ptr<TemplateXYGNode, YogaTreeDeleter>;

void ApplyOptionalDimension(TemplateXYGNodeRef node, const std::optional<float>& value,
                            void (*setter)(TemplateXYGNodeRef, float)) {
  if (value.has_value()) {
    setter(node, *value);
  }
}

struct MeasureContext { const ComponentNode* component; bool* invalid; };

TemplateXYGSize Measure(TemplateXYGNodeConstRef node, float width, TemplateXYGMeasureMode wm,
                       float height, TemplateXYGMeasureMode hm) {
  auto* context = static_cast<MeasureContext*>(TemplateXYGNodeGetContext(node));
  auto size = context->component->measure(width, static_cast<MeasureMode>(wm), height, static_cast<MeasureMode>(hm));
  if (!std::isfinite(size.width) || !std::isfinite(size.height) || size.width < 0 || size.height < 0) {
    *context->invalid = true;
    return {0, 0};
  }
  auto constrain = [](float value, float bound, TemplateXYGMeasureMode mode) {
    return mode == TemplateXYGMeasureModeExactly ? bound : mode == TemplateXYGMeasureModeAtMost ? std::min(value, bound) : value;
  };
  return {constrain(size.width, width, wm), constrain(size.height, height, hm)};
}

TemplateXYGNodeRef BuildYogaTree(const ComponentNode& component, TemplateXYGConfigRef config,
                               std::vector<std::unique_ptr<MeasureContext>>& contexts, bool* invalid) {
  TemplateXYGNodeRef node = TemplateXYGNodeNewWithConfig(config);
  ApplyOptionalDimension(node, component.layout.width, TemplateXYGNodeStyleSetWidth);
  ApplyOptionalDimension(node, component.layout.height, TemplateXYGNodeStyleSetHeight);
  ApplyOptionalDimension(node, component.layout.min_width, TemplateXYGNodeStyleSetMinWidth);
  ApplyOptionalDimension(node, component.layout.min_height, TemplateXYGNodeStyleSetMinHeight);
  ApplyOptionalDimension(node, component.layout.max_width, TemplateXYGNodeStyleSetMaxWidth);
  ApplyOptionalDimension(node, component.layout.max_height, TemplateXYGNodeStyleSetMaxHeight);
  TemplateXYGNodeStyleSetFlexGrow(node, component.layout.flex_grow);
  TemplateXYGNodeStyleSetFlexShrink(node, component.layout.flex_shrink);
  TemplateXYGNodeStyleSetPadding(node, TemplateXYGEdgeAll, component.layout.padding);
  TemplateXYGNodeStyleSetGap(node, TemplateXYGGutterAll, component.layout.gap);
  ApplyOptionalDimension(node, component.layout.aspect_ratio, TemplateXYGNodeStyleSetAspectRatio);
  TemplateXYGNodeStyleSetFlexDirection(node, component.layout.flex_direction == FlexDirection::kRow
                                                 ? TemplateXYGFlexDirectionRow
                                                 : TemplateXYGFlexDirectionColumn);

  if (component.measure) {
    contexts.push_back(std::make_unique<MeasureContext>(MeasureContext{&component, invalid}));
    TemplateXYGNodeSetContext(node, contexts.back().get());
    TemplateXYGNodeSetMeasureFunc(node, Measure);
  }

  for (size_t index = 0; index < component.children.size(); ++index) {
    TemplateXYGNodeRef child = BuildYogaTree(component.children[index], config, contexts, invalid);
    TemplateXYGNodeInsertChild(node, child, index);
  }
  return node;
}

void CollectFrames(const ComponentNode& component, TemplateXYGNodeRef node, float parent_x,
                   float parent_y, LayoutResult* result) {
  const float x = parent_x + TemplateXYGNodeLayoutGetLeft(node);
  const float y = parent_y + TemplateXYGNodeLayoutGetTop(node);
  result->frames.push_back(LayoutFrame{
      .component_id = component.id,
      .frame =
          Rect{
              .x = x,
              .y = y,
              .width = TemplateXYGNodeLayoutGetWidth(node),
              .height = TemplateXYGNodeLayoutGetHeight(node),
          },
  });
  for (size_t index = 0; index < component.children.size(); ++index) {
    CollectFrames(component.children[index], TemplateXYGNodeGetChild(node, index), x, y, result);
  }
}

Status ValidateTree(const ComponentNode& component, std::unordered_set<std::string>* identifiers) {
  if (component.measure && !component.children.empty()) return Status::InvalidArgument("measured node must be a leaf");
  if (component.id.empty()) {
    return Status::InvalidArgument("component id must not be empty");
  }
  if (!identifiers->insert(component.id).second) {
    return Status::InvalidArgument("duplicate component id: " + component.id);
  }
  for (const ComponentNode& child : component.children) {
    Status status = ValidateTree(child, identifiers);
    if (!status.ok()) {
      return status;
    }
  }
  return Status::Ok();
}

}  // namespace

Status YogaLayoutEngine::Layout(const ComponentNode& root, Size constraint,
                                LayoutResult* result) const {
  if (result == nullptr) {
    return Status::InvalidArgument("layout result must not be null");
  }
  if (!std::isfinite(constraint.width) || std::isinf(constraint.height) ||
      constraint.width < 0.0F || constraint.height < 0.0F) {
    return Status::InvalidArgument("layout constraint must be finite and non-negative");
  }

  std::unordered_set<std::string> identifiers;
  Status validation = ValidateTree(root, &identifiers);
  if (!validation.ok()) {
    return validation;
  }

  TemplateXYGConfigRef config = TemplateXYGConfigNew();
  if (config == nullptr) {
    return Status::Internal("failed to create Yoga config");
  }
  TemplateXYGConfigSetUseWebDefaults(config, false);
  bool invalid_measure = false;
  std::vector<std::unique_ptr<MeasureContext>> contexts;
  YogaTree tree(BuildYogaTree(root, config, contexts, &invalid_measure));
  TemplateXYGNodeCalculateLayout(tree.get(), constraint.width, constraint.height,
                                 TemplateXYGDirectionLTR);

  LayoutResult next_result;
  next_result.frames.reserve(identifiers.size());
  CollectFrames(root, tree.get(), 0.0F, 0.0F, &next_result);
  tree.reset();
  TemplateXYGConfigFree(config);
  if (invalid_measure) return Status::InvalidArgument("native text measurement failed");
  *result = std::move(next_result);
  return Status::Ok();
}

}  // namespace templatex
