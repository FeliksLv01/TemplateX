#include "core/layout/yoga/yoga_layout_engine.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <unordered_set>
#include <utility>

#include "third_party/yoga/templatex_yoga.h"

#include "core/layout/yoga/yoga_logging.h"

namespace templatex {
namespace {

void ApplyStyle(TemplateXYGNodeRef node, const LayoutStyle& style) {
  TemplateXYGNodeStyleSetDisplay(
      node, style.display_none ? TemplateXYGDisplayNone : TemplateXYGDisplayFlex);
  TemplateXYGNodeStyleSetOverflow(
      node, style.scroll_container ? TemplateXYGOverflowScroll : TemplateXYGOverflowVisible);
  TemplateXYGNodeStyleSetPositionType(
      node, style.absolute ? TemplateXYGPositionTypeAbsolute : TemplateXYGPositionTypeRelative);
  const TemplateXYGEdge edges[] = {TemplateXYGEdgeTop, TemplateXYGEdgeRight, TemplateXYGEdgeBottom,
                                   TemplateXYGEdgeLeft};
  for (size_t i = 0; i < 4; ++i) {
    TemplateXYGNodeStyleSetPosition(node, edges[i], style.inset[i].value_or(NAN));
  }
  // Omitted and explicit auto both use Yoga's default auto dimension.
  if (style.width) {
    TemplateXYGNodeStyleSetWidth(node, *style.width);
  } else {
    TemplateXYGNodeStyleSetWidthAuto(node);
  }
  if (style.height) {
    TemplateXYGNodeStyleSetHeight(node, *style.height);
  } else {
    TemplateXYGNodeStyleSetHeightAuto(node);
  }
  TemplateXYGNodeStyleSetMinWidth(node, style.min_width.value_or(NAN));
  TemplateXYGNodeStyleSetMinHeight(node, style.min_height.value_or(NAN));
  TemplateXYGNodeStyleSetMaxWidth(node, style.max_width.value_or(NAN));
  TemplateXYGNodeStyleSetMaxHeight(node, style.max_height.value_or(NAN));
  TemplateXYGNodeStyleSetAspectRatio(node, style.aspect_ratio.value_or(NAN));
  TemplateXYGNodeStyleSetFlexGrow(node, style.flex_grow);
  TemplateXYGNodeStyleSetFlexShrink(node, style.flex_shrink);
  TemplateXYGNodeStyleSetPadding(node, TemplateXYGEdgeAll, style.padding);
  TemplateXYGNodeStyleSetGap(node, TemplateXYGGutterAll, style.gap);
  TemplateXYGNodeStyleSetBorder(node, TemplateXYGEdgeTop, style.border[0]);
  TemplateXYGNodeStyleSetBorder(node, TemplateXYGEdgeRight, style.border[1]);
  TemplateXYGNodeStyleSetBorder(node, TemplateXYGEdgeBottom, style.border[2]);
  TemplateXYGNodeStyleSetBorder(node, TemplateXYGEdgeLeft, style.border[3]);
  TemplateXYGNodeStyleSetFlexDirection(node, style.flex_direction == FlexDirection::kRow
                                                 ? TemplateXYGFlexDirectionRow
                                                 : TemplateXYGFlexDirectionColumn);
}

Status ValidateTree(const ComponentNode& component, std::unordered_set<std::string>& ids,
                    std::vector<const ComponentNode*>& order, size_t depth = 0) {
  if (depth > 32 || ids.size() >= 1000) {
    return Status::InvalidArgument("layout tree budget exceeded");
  }
  if (component.measure && !component.children.empty()) {
    return Status::InvalidArgument("measured node must be a leaf");
  }
  if (component.id.empty() || !ids.insert(component.id).second) {
    return Status::InvalidArgument("empty or duplicate component id: " + component.id);
  }
  order.push_back(&component);
  for (const auto& child : component.children) {
    auto status = ValidateTree(child, ids, order, depth + 1);
    if (!status.ok()) {
      return status;
    }
  }
  return Status::Ok();
}

bool SameConstraint(float a, float b) { return a == b || (std::isnan(a) && std::isnan(b)); }

}  // namespace

MeasureFunction MakeTextMeasureFunction(TXTypedTextMeasurer typed, void* context,
                                        std::shared_ptr<const TextMeasureInput> text_input) {
  return [typed, context, text_input = std::move(text_input)](float w, MeasureMode wm, float h,
                                                              MeasureMode hm) {
    const auto& input = *text_input;
    const TXTextMeasureSpec spec{input.text.data(), input.text.size(),    input.font_size,
                                 input.font_weight, input.max_lines,      input.text_align,
                                 input.line_height, input.letter_spacing, input.rich};
    MeasuredSize size{NAN, NAN};
    typed(context, &spec, w, static_cast<int>(wm), h, static_cast<int>(hm), &size.width,
          &size.height);
    return size;
  };
}

MeasureFunction MakeTextMeasureFunction(TextMeasureCallback callback, void* context,
                                        std::string request) {
  return [callback, context, request = std::move(request)](float w, MeasureMode wm, float h,
                                                           MeasureMode hm) {
    MeasuredSize size{NAN, NAN};
    callback(context, request.c_str(), w, static_cast<int>(wm), h, static_cast<int>(hm),
             &size.width, &size.height);
    return size;
  };
}

// Entire object, including callbacks and Yoga contexts, belongs to the layout
// runner. Input DTOs are read only during synchronization and never retained.
struct YogaLayoutEngine::Impl {
  struct Node {
    TemplateXYGNodeRef yoga;
    std::string id;
    ComponentType type;
    std::string custom_type;
    LayoutStyle style;
    MeasureFunction measure;
    std::optional<std::string> measure_input;
    std::shared_ptr<const TextMeasureInput> text_input;
    Impl* owner;

    Node(TemplateXYGConfigRef config, const ComponentNode& source, Impl* engine)
        : yoga(TemplateXYGNodeNewWithConfig(config)),
          id(source.id),
          type(source.type),
          custom_type(source.custom_type),
          owner(engine) {
      TemplateXYGNodeSetContext(yoga, this);
      ApplyStyle(yoga, style);
    }

    ~Node() { TemplateXYGNodeFree(yoga); }
  };

  TemplateXYGConfigRef config = TemplateXYGConfigNew();
  std::map<std::string, std::unique_ptr<Node>, std::less<>> nodes;
  Statistics statistics;
  bool invalid_measure = false;
  bool has_layout = false;
  Size constraint;
  std::string root_id;

  Impl() {
    ConfigureYogaLogging(config);
    TemplateXYGConfigSetUseWebDefaults(config, false);
  }

  ~Impl() {
    // Nodes are independently owned, not recursively freed by Yoga. Disconnect
    // all links while every target is still alive, then release nodes/config.
    for (auto& [id, node] : nodes) {
      TemplateXYGNodeRemoveAllChildren(node->yoga);
    }
    nodes.clear();
    TemplateXYGConfigFree(config);
  }

  static TemplateXYGSize Measure(TemplateXYGNodeConstRef yoga, float width,
                                 TemplateXYGMeasureMode wm, float height,
                                 TemplateXYGMeasureMode hm) noexcept {
    auto& node = *static_cast<Node*>(TemplateXYGNodeGetContext(yoga));
    ++node.owner->statistics.measurements;
    MeasuredSize size{NAN, NAN};
    try {
      size =
          node.measure(width, static_cast<MeasureMode>(wm), height, static_cast<MeasureMode>(hm));
    } catch (...) {
      // Never unwind through Yoga's noexcept/no-exceptions frames. Reuse the
      // invalid-measure path so no frame is published and retry invalidates caches.
      node.owner->invalid_measure = true;
      return {0, 0};
    }
    if (!std::isfinite(size.width) || !std::isfinite(size.height) || size.width < 0 ||
        size.height < 0) {
      node.owner->invalid_measure = true;
      return {0, 0};
    }
    auto constrain = [](float value, float bound, TemplateXYGMeasureMode mode) {
      return mode == TemplateXYGMeasureModeExactly  ? bound
             : mode == TemplateXYGMeasureModeAtMost ? std::min(value, bound)
                                                    : value;
    };
    return {constrain(size.width, width, wm), constrain(size.height, height, hm)};
  }

  void Synchronize(const std::vector<const ComponentNode*>& order) {
    decltype(nodes) next;
    for (const auto* source : order) {
      auto found = nodes.find(source->id);
      if (found != nodes.end() && found->second->type == source->type &&
          found->second->custom_type == source->custom_type) {
        next.emplace(source->id, std::move(found->second));
        nodes.erase(found);
      } else {
        next.emplace(source->id, std::make_unique<Node>(config, *source, this));
        ++statistics.created;
      }
    }
    // Detach changed lists before any insertion: reparenting and reversed
    // ancestry cannot temporarily give a Yoga node two owners or a cycle.
    for (auto& [id, node] : nodes) {
      if (auto parent = TemplateXYGNodeGetParent(node->yoga)) {
        TemplateXYGNodeRemoveChild(parent, node->yoga);
      }
      TemplateXYGNodeRemoveAllChildren(node->yoga);
    }
    std::map<TemplateXYGNodeRef, TemplateXYGNodeRef> desired_parent;
    for (const auto* source : order) {
      auto parent = next.at(source->id)->yoga;
      for (const auto& child : source->children) {
        desired_parent.emplace(next.at(child.id)->yoga, parent);
      }
    }
    for (const auto* source : order) {
      auto parent = next.at(source->id)->yoga;
      for (size_t i = 0; i < TemplateXYGNodeGetChildCount(parent);) {
        auto child = TemplateXYGNodeGetChild(parent, i);
        auto wanted = desired_parent.find(child);
        if (wanted == desired_parent.end() || wanted->second != parent) {
          TemplateXYGNodeRemoveChild(parent, child);
        } else {
          ++i;
        }
      }
    }
    statistics.removed += nodes.size();
    nodes = std::move(next);
    for (const auto* source : order) {
      auto& node = *nodes.at(source->id);
      if (node.style != source->layout) {
        ApplyStyle(node.yoga, source->layout);
        node.style = source->layout;
      }
      const bool had_measure = static_cast<bool>(node.measure);
      const bool has_measure = static_cast<bool>(source->measure);
      const bool measure_changed = has_measure && (!had_measure || !source->measure_input ||
                                                   node.measure_input != source->measure_input);
      node.measure = source->measure;
      node.measure_input = source->measure_input;
      node.text_input.reset();
      if (had_measure != has_measure) {
        if (had_measure) {
          TemplateXYGNodeMarkDirty(node.yoga);
        }
        TemplateXYGNodeSetMeasureFunc(node.yoga, has_measure ? Measure : nullptr);
      }
      if (measure_changed) {
        TemplateXYGNodeMarkDirty(node.yoga);
      }
    }
    for (const auto* source : order) {
      auto parent = nodes.at(source->id)->yoga;
      for (size_t i = 0; i < source->children.size(); ++i) {
        auto child = nodes.at(source->children[i].id)->yoga;
        if (i < TemplateXYGNodeGetChildCount(parent) &&
            TemplateXYGNodeGetChild(parent, i) == child) {
          continue;
        }
        // Within-parent reorder moves only the affected child. Clearing the
        // whole list would throw away unrelated siblings' measurement caches.
        if (TemplateXYGNodeGetParent(child) == parent) {
          TemplateXYGNodeRemoveChild(parent, child);
        }
        TemplateXYGNodeInsertChild(parent, child, i);
      }
    }
  }

  void Collect(TemplateXYGNodeRef yoga, float parent_x, float parent_y,
               LayoutResult& result) const {
    const auto& source = *static_cast<Node*>(TemplateXYGNodeGetContext(yoga));
    const float x = parent_x + TemplateXYGNodeLayoutGetLeft(yoga);
    const float y = parent_y + TemplateXYGNodeLayoutGetTop(yoga);
    result.frames.push_back(
        {source.id,
         {x, y, TemplateXYGNodeLayoutGetWidth(yoga), TemplateXYGNodeLayoutGetHeight(yoga)}});
    for (size_t i = 0; i < TemplateXYGNodeGetChildCount(yoga); ++i) {
      Collect(TemplateXYGNodeGetChild(yoga, i), x, y, result);
    }
  }
};

YogaLayoutEngine::YogaLayoutEngine() : impl_(std::make_unique<Impl>()) {}

YogaLayoutEngine::~YogaLayoutEngine() = default;

YogaLayoutEngine::Statistics YogaLayoutEngine::statistics() const { return impl_->statistics; }

Status YogaLayoutEngine::UpdateNode(const ComponentNode& source) {
  return UpdateNode(source, nullptr);
}

Status YogaLayoutEngine::UpdateNode(const ComponentNode& source,
                                    std::shared_ptr<const TextMeasureInput> text_input) {
  if (source.id.empty() || !source.children.empty()) {
    return Status::InvalidArgument("sparse layout update requires one node");
  }
  auto found = impl_->nodes.find(source.id);
  if (found != impl_->nodes.end() &&
      (found->second->type != source.type || found->second->custom_type != source.custom_type)) {
    return Status::InvalidArgument("layout type replacement requires delete/create");
  }
  if (found == impl_->nodes.end()) {
    found =
        impl_->nodes
            .emplace(source.id, std::make_unique<Impl::Node>(impl_->config, source, impl_.get()))
            .first;
    ++impl_->statistics.created;
  }
  auto& node = *found->second;
  if (source.measure && TemplateXYGNodeGetChildCount(node.yoga)) {
    return Status::InvalidArgument("measured node must be a leaf");
  }
  if (node.style != source.layout) {
    ApplyStyle(node.yoga, source.layout);
    node.style = source.layout;
  }
  const bool had_measure = static_cast<bool>(node.measure);
  const bool has_measure = static_cast<bool>(source.measure);
  const bool same_input = text_input
                              ? node.text_input && *node.text_input == *text_input
                              : source.measure_input && source.measure_input == node.measure_input;
  const bool changed = has_measure && (!had_measure || !same_input);
  node.text_input = std::move(text_input);
  node.measure = source.measure;
  node.measure_input = source.measure_input;
  if (had_measure != has_measure) {
    if (had_measure) {
      TemplateXYGNodeMarkDirty(node.yoga);
    }
    TemplateXYGNodeSetMeasureFunc(node.yoga, has_measure ? Impl::Measure : nullptr);
  }
  if (changed) {
    TemplateXYGNodeMarkDirty(node.yoga);
  }
  return Status::Ok();
}

Status YogaLayoutEngine::InsertChild(std::string_view parent_id, std::string_view child_id,
                                     size_t index) {
  auto parent = impl_->nodes.find(parent_id);
  auto child = impl_->nodes.find(child_id);
  if (parent == impl_->nodes.end() || child == impl_->nodes.end() || parent->second->measure ||
      TemplateXYGNodeGetParent(child->second->yoga) ||
      index > TemplateXYGNodeGetChildCount(parent->second->yoga)) {
    return Status::InvalidArgument("invalid Yoga insertion");
  }
  for (auto ancestor = parent->second->yoga; ancestor;
       ancestor = TemplateXYGNodeGetParent(ancestor)) {
    if (ancestor == child->second->yoga) {
      return Status::InvalidArgument("Yoga hierarchy cycle");
    }
  }
  TemplateXYGNodeInsertChild(parent->second->yoga, child->second->yoga, index);
  return Status::Ok();
}

Status YogaLayoutEngine::RemoveChild(std::string_view parent_id, std::string_view child_id) {
  auto parent = impl_->nodes.find(parent_id);
  auto child = impl_->nodes.find(child_id);
  if (parent == impl_->nodes.end() || child == impl_->nodes.end() ||
      TemplateXYGNodeGetParent(child->second->yoga) != parent->second->yoga) {
    return Status::InvalidArgument("invalid Yoga removal");
  }
  TemplateXYGNodeRemoveChild(parent->second->yoga, child->second->yoga);
  return Status::Ok();
}

void YogaLayoutEngine::DestroyNode(std::string_view id) {
  auto found = impl_->nodes.find(id);
  if (found == impl_->nodes.end()) {
    return;
  }
  auto yoga = found->second->yoga;
  if (auto parent = TemplateXYGNodeGetParent(yoga)) {
    TemplateXYGNodeRemoveChild(parent, yoga);
  }
  TemplateXYGNodeRemoveAllChildren(yoga);
  impl_->nodes.erase(found);
  ++impl_->statistics.removed;
  impl_->has_layout = false;
}

Status YogaLayoutEngine::Layout(const ComponentNode& root, Size constraint, LayoutResult* result) {
  if (!result) {
    return Status::InvalidArgument("layout result must not be null");
  }
  if (!std::isfinite(constraint.width) || std::isinf(constraint.height) || constraint.width < 0 ||
      constraint.height < 0) {
    return Status::InvalidArgument("layout constraint must be finite and non-negative");
  }
  std::unordered_set<std::string> ids;
  std::vector<const ComponentNode*> order;
  auto validation = ValidateTree(root, ids, order);
  if (!validation.ok()) {
    return validation;
  }
  impl_->Synchronize(order);
  return Layout(root.id, constraint, result);
}

Status YogaLayoutEngine::Layout(std::string_view root, Size constraint, LayoutResult* result) {
  auto found = impl_->nodes.find(root);
  if (!result || found == impl_->nodes.end() || TemplateXYGNodeGetParent(found->second->yoga)) {
    return Status::InvalidArgument("invalid layout root/result");
  }
  if (!std::isfinite(constraint.width) || std::isinf(constraint.height) || constraint.width < 0 ||
      constraint.height < 0) {
    return Status::InvalidArgument("layout constraint must be finite and non-negative");
  }
  auto yoga = found->second->yoga;
  impl_->invalid_measure = false;
  if (!impl_->has_layout || impl_->root_id != root || TemplateXYGNodeIsDirty(yoga) ||
      !SameConstraint(constraint.width, impl_->constraint.width) ||
      !SameConstraint(constraint.height, impl_->constraint.height)) {
    ++impl_->statistics.layouts;
    TemplateXYGNodeCalculateLayout(yoga, constraint.width, constraint.height,
                                   TemplateXYGDirectionLTR);
  }
  if (impl_->invalid_measure) {
    // Failed native results must not become valid Yoga measurement cache entries.
    for (auto& [id, node] : impl_->nodes) {
      if (node->measure) {
        TemplateXYGNodeMarkDirty(node->yoga);
      }
    }
    impl_->has_layout = false;
    return Status::InvalidArgument("native text measurement failed");
  }
  impl_->has_layout = true;
  impl_->constraint = constraint;
  impl_->root_id = root;
  LayoutResult next;
  next.frames.reserve(impl_->nodes.size());
  impl_->Collect(yoga, 0, 0, next);
  *result = std::move(next);
  return Status::Ok();
}
}  // namespace templatex
