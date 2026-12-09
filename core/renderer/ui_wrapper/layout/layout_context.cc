#include "core/renderer/ui_wrapper/layout/layout_context.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "core/layout/yoga/yoga_layout_engine.h"
#include "core/renderer/ui_wrapper/layout/layout_snapshot_json.h"
#include "core/renderer/ui_wrapper/layout/view_flattener.h"

namespace templatex {
namespace {
Status ValidateHierarchy(const painting::LayoutNodes& nodes, const std::string& id,
                         const std::string& parent, size_t depth,
                         std::set<std::string, std::less<>>& visited) {
  auto found = nodes.find(id);
  if (found == nodes.end() || depth > 32 || !visited.insert(id).second ||
      found->second->parent != parent) {
    return Status::InvalidArgument("invalid layout hierarchy");
  }
  for (const auto& child : found->second->children) {
    auto status = ValidateHierarchy(nodes, child, id, depth + 1, visited);
    if (!status.ok()) {
      return status;
    }
  }
  return Status::Ok();
}

Status SyncMutationsToYoga(YogaLayoutEngine& engine, const MutationBatch& mutations) {
  for (const auto& mutation : mutations) {
    auto status = std::visit(Overloaded{[&](const CreateNode& op) -> Status {
                                          ComponentNode node;
                                          node.id = op.id;
                                          node.type = op.type;
                                          node.custom_type = op.custom_type;
                                          return engine.UpdateNode(node);
                                        },
                                        [&](const RemoveChild& op) -> Status {
                                          return engine.RemoveChild(op.parent, op.child);
                                        },
                                        [&](const InsertChild& op) -> Status {
                                          return engine.InsertChild(op.parent, op.child, op.index);
                                        },
                                        [&](const DeleteNode& op) -> Status {
                                          engine.DestroyNode(op.id);
                                          return Status::Ok();
                                        },
                                        [](const auto&) { return Status::Ok(); }},
                             mutation);
    if (!status.ok()) {
      return status;
    }
  }
  return Status::Ok();
}

Status RebuildYogaTree(YogaLayoutEngine& engine, const painting::LayoutNodes& nodes,
                       std::set<std::string, std::less<>>& dirty) {
  for (const auto& [id, record] : nodes) {
    ComponentNode node;
    node.id = id;
    node.type = record->data.type;
    node.custom_type = record->data.custom_type;
    if (auto status = engine.UpdateNode(node); !status.ok()) {
      return status;
    }
    dirty.insert(id);
  }
  for (const auto& [id, record] : nodes) {
    for (size_t i = 0; i < record->children.size(); ++i) {
      if (auto status = engine.InsertChild(id, record->children[i], i); !status.ok()) {
        return status;
      }
    }
  }
  return Status::Ok();
}

float ComputeWaterfallWidth(const ElementData& parent_data, const std::string& id,
                            float requested_width) {
  bool is_full_span = false;
  const auto& items = parent_data.list_items.Get();
  for (const auto& item_val : items) {
    const auto* obj = item_val.As<Value::Object>();
    if (!obj) {
      continue;
    }
    auto id_it = obj->find("id");
    if (id_it != obj->end() && id_it->second.AsString() == id) {
      auto fs_it = obj->find("fullSpan");
      is_full_span = fs_it != obj->end() && fs_it->second.AsBool().value_or(false);
      break;
    }
  }
  const float list_w = parent_data.layout.width.value_or(requested_width);
  const float inner_w =
      std::max(1.0f, list_w - parent_data.layout.padding * 2.0f - parent_data.layout.border[1] -
                         parent_data.layout.border[3]);
  if (is_full_span) {
    return inner_w;
  }
  const float cols = static_cast<float>(parent_data.span_count);
  return std::max(1.0f, (inner_w - parent_data.layout.gap * (cols - 1.0f)) / cols);
}

Status PrepareTextMeasure(const ElementData& data, ComponentNode& node, TXTypedTextMeasurer typed,
                          TextMeasureCallback callback, void* context,
                          std::shared_ptr<const TextMeasureInput>& text_input) {
  if (!typed && !callback && !node.layout.height) {
    return Status::InvalidArgument("auto-height Text requires platform text measurer");
  }
  if (typed) {
    const bool field = data.type == ComponentType::kTextField;
    const uint8_t alignment = data.text_align == TextAlign::kCenter  ? TXTextCenter
                              : data.text_align == TextAlign::kRight ? TXTextRight
                                                                     : TXTextLeft;
    const bool rich = data.type == ComponentType::kRichText;
    text_input = std::make_shared<TextMeasureInput>(
        TextMeasureInput{rich    ? EncodeRichSpansJson(data)
                         : field ? " "
                                 : data.text,
                         data.font_size, data.font_weight, field ? 1 : data.max_lines, alignment,
                         data.line_height, data.letter_spacing, rich});
    node.measure = MakeTextMeasureFunction(typed, context, text_input);
  } else if (callback) {
    auto request = EncodeLegacyTextMeasureRequest(data);
    node.measure_input = request;
    node.measure = MakeTextMeasureFunction(callback, context, std::move(request));
  }
  return Status::Ok();
}

Status PrepareLayoutNode(YogaLayoutEngine& engine, const painting::LayoutNodes& nodes,
                         const std::string& id, const std::string& root, float requested_width,
                         TXTypedTextMeasurer typed, TextMeasureCallback callback, void* context) {
  const auto& record = *nodes.at(id);
  const auto& data = record.data;
  std::shared_ptr<const TextMeasureInput> text_input;
  ComponentNode node;
  node.id = id;
  node.type = data.type;
  node.custom_type = data.custom_type;
  node.layout = data.layout;
  node.layout.scroll_container = data.type == ComponentType::kScroll;
  if (!record.parent.empty()) {
    const auto& parent_data = nodes.at(record.parent)->data;
    if (parent_data.type == ComponentType::kScroll) {
      node.layout.flex_shrink = 0;
    } else if (parent_data.type == ComponentType::kTabs) {
      const float bar_h = static_cast<float>(parent_data.Controls().tab_bar_height);
      node.layout.absolute = true;
      node.layout.inset = {bar_h, 0.0f, 0.0f, 0.0f};
    } else if (parent_data.type == ComponentType::kList && parent_data.span_count > 1 &&
               parent_data.orientation == Orientation::kVertical && !node.layout.width) {
      node.layout.width = ComputeWaterfallWidth(parent_data, id, requested_width);
    }
  }
  if (data.type == ComponentType::kRichText || data.type == ComponentType::kText ||
      data.type == ComponentType::kTextField) {
    if (auto status = PrepareTextMeasure(data, node, typed, callback, context, text_input);
        !status.ok()) {
      return status;
    }
  }
  if (id == root) {
    if (!node.layout.width) {
      node.layout.width = requested_width;
    }
    if (node.layout.aspect_ratio && !node.layout.height) {
      node.layout.height = *node.layout.width / *node.layout.aspect_ratio;
    }
  }
  return engine.UpdateNode(node, std::move(text_input));
}
}  // namespace

struct LayoutContext::Impl {
  using Node = painting::LayoutNode;
  painting::LayoutNodes nodes;
  uint64_t generation = 0;
  std::string root;
  std::set<std::string, std::less<>> dirty;
  bool rebuild_yoga = false;
  bool collect_painting = false;
  TXTypedTextMeasurer typed_measure = nullptr;
  bool painting_ready = false;
  RenderBatch pending;
  painting::FlattenedTree previous;
  std::optional<painting::FlattenedTree> next_paint;
  bool paint_dirty = true;
};

LayoutContext::LayoutContext(bool collect_painting_operations)
    : engine(std::make_unique<YogaLayoutEngine>()), impl_(std::make_unique<Impl>()) {
  impl_->collect_painting = collect_painting_operations;
}

LayoutContext::~LayoutContext() = default;

RenderBatch LayoutContext::TakeRenderBatch() {
  RenderBatch batch;
  if (impl_->painting_ready && impl_->next_paint) {
    batch.mutations.swap(impl_->pending.mutations);
    impl_->previous = std::move(*impl_->next_paint);
    impl_->next_paint.reset();
  }
  impl_->painting_ready = false;
  return batch;
}

Status LayoutContext::Apply(const MutationBatch& mutations) {
  if (mutations.empty()) {
    return Status::Ok();
  }
  auto next = impl_->nodes;
  auto root = impl_->root;
  std::map<std::string, std::shared_ptr<Impl::Node>, std::less<>> edited;
  auto edit = [&](const std::string& id) -> Impl::Node* {
    auto found = next.find(id);
    if (found == next.end()) {
      return nullptr;
    }
    auto existing = edited.find(id);
    if (existing != edited.end()) {
      return existing->second.get();
    }
    auto copy = std::make_shared<Impl::Node>(*found->second);
    next[id] = copy;
    edited[id] = copy;
    return copy.get();
  };
  bool needs_layout = false;
  bool structural = false;
  auto dirty = impl_->dirty;
  for (const auto& mutation : mutations) {
    auto status = std::visit(
        Overloaded{[&](const CreateNode& op) -> Status {
                     if (op.id.empty() || next.contains(op.id)) {
                       return Status::InvalidArgument("duplicate or empty create id");
                     }
                     if (ComponentName(op.type).empty() && op.type != ComponentType::kCustom) {
                       return Status::InvalidArgument("invalid node type");
                     }
                     auto node = std::make_shared<Impl::Node>();
                     node->id = op.id;
                     node->generation = ++impl_->generation;
                     node->data.type = op.type;
                     node->data.custom_type = op.custom_type;
                     next.emplace(op.id, node);
                     edited.emplace(op.id, node);
                     structural = true;
                     dirty.insert(op.id);
                     return Status::Ok();
                   },
                   [&](const SetProperty& op) -> Status {
                     auto* node = edit(op.id);
                     if (!node) {
                       return Status::InvalidArgument("property node missing");
                     }
                     auto status = node->data.ApplyProperty(op.domain, op.name, op.value);
                     if (!status.ok()) {
                       return status;
                     }
                     const auto* property = FindProperty(node->data.type, op.domain, op.name);
                     if (impl_->collect_painting) {
                       painting::RecordPaintProperty(*node, op, property);
                     }
                     if ((property && AffectsLayout(property->scope)) ||
                         FindInternalProperty(op.domain, op.name) == InternalProperty::kFlexDirection) {
                       needs_layout = true;
                       dirty.insert(op.id);
                     }
                     return Status::Ok();
                   },
                   [&](const SetEvent& op) -> Status {
                     auto* node = edit(op.id);
                     if (!node) {
                       return Status::InvalidArgument("event node missing");
                     }
                     node->data.action = op.handle;
                     return Status::Ok();
                   },
                   [&](const RemoveChild& op) -> Status {
                     auto* parent = edit(op.parent);
                     auto* child = edit(op.child);
                     if (!parent || !child || child->parent != op.parent) {
                       return Status::InvalidArgument("remove relationship missing");
                     }
                     auto found =
                         std::find(parent->children.begin(), parent->children.end(), op.child);
                     if (found == parent->children.end()) {
                       return Status::InvalidArgument("remove child missing");
                     }
                     parent->children.erase(found);
                     child->parent.clear();
                     structural = true;
                     return Status::Ok();
                   },
                   [&](const InsertChild& op) -> Status {
                     auto* parent = edit(op.parent);
                     auto* child = edit(op.child);
                     if (!parent || !child || parent == child || !child->parent.empty() ||
                         op.index > parent->children.size()) {
                       return Status::InvalidArgument("invalid insert relationship");
                     }
                     parent->children.insert(parent->children.begin() + op.index, op.child);
                     child->parent = op.parent;
                     structural = true;
                     return Status::Ok();
                   },
                   [&](const DeleteNode& op) -> Status {
                     auto found = next.find(op.id);
                     if (found == next.end() || !found->second->parent.empty() ||
                         !found->second->children.empty()) {
                       return Status::InvalidArgument("delete requires a detached leaf");
                     }
                     next.erase(found);
                     edited.erase(op.id);
                     dirty.erase(op.id);
                     if (root == op.id) {
                       root.clear();
                     }
                     structural = true;
                     return Status::Ok();
                   },
                   [&](const SetRoot& op) -> Status {
                     if (!root.empty()) {
                       dirty.insert(root);
                     }
                     if (!op.id.empty()) {
                       dirty.insert(op.id);
                     }
                     root = op.id;
                     structural = true;
                     return Status::Ok();
                   },
                   [](const auto&) {
                     return Status::InvalidArgument("layout output is not an engine mutation");
                   }},
        mutation);
    if (!status.ok()) {
      return status;
    }
  }
  if (structural) {
    if (next.size() > 1000) {
      return Status::InvalidArgument("layout node budget exceeded");
    }
    std::set<std::string, std::less<>> visited;
    if (!root.empty()) {
      auto status = ValidateHierarchy(next, root, {}, 0, visited);
      if (!status.ok()) {
        return status;
      }
    }
    if (visited.size() != next.size()) {
      return Status::InvalidArgument("unattached layout node");
    }
  }
  // Apply validated relationships directly to the persistent Yoga tree. Style
  // and measurement inputs are prepared only for dirty nodes at layout time.
  if (!impl_->rebuild_yoga) {
    auto status = SyncMutationsToYoga(*engine, mutations);
    if (!status.ok()) {
      impl_->rebuild_yoga = true;
      layout_valid = false;
      return status;
    }
  }
  impl_->nodes = std::move(next);
  impl_->root = std::move(root);
  impl_->dirty = std::move(dirty);
  if (needs_layout || structural) {
    layout_valid = false;
  }
  if (impl_->collect_painting) {
    impl_->painting_ready = false;
    impl_->paint_dirty = true;
  }
  applied_mutations += mutations.size();
  return Status::Ok();
}

std::string LayoutContext::Render(float requested_width, TextMeasureCallback callback,
                                  void* context, uint64_t data_revision, bool emit_snapshot) {
  return Render(requested_width, callback, context, data_revision, emit_snapshot, nullptr);
}

std::string LayoutContext::Render(float requested_width, TextMeasureCallback callback,
                                  void* context, uint64_t data_revision, bool emit_snapshot,
                                  TXTypedTextMeasurer typed) {
  impl_->painting_ready = false;
  if (!std::isfinite(requested_width) || requested_width < 160 || requested_width > 4096) {
    return EncodeLayoutError("width must be in [160,4096]");
  }
  if (impl_->root.empty()) {
    return EncodeLayoutError("no template loaded");
  }
  if (impl_->typed_measure != typed || measure != callback || measure_context != context) {
    impl_->rebuild_yoga = true;
    impl_->typed_measure = typed;
    measure = callback;
    measure_context = context;
    layout_valid = false;
  }
  const bool layout_changed = !layout_valid || width != requested_width;
  if (layout_changed) {
    layout_valid = false;
    if (impl_->rebuild_yoga) {
      engine = std::make_unique<YogaLayoutEngine>();
      if (auto status = RebuildYogaTree(*engine, impl_->nodes, impl_->dirty); !status.ok()) {
        return EncodeLayoutError(status.message());
      }
      impl_->rebuild_yoga = false;
    }
    if (width != requested_width) {
      impl_->dirty.insert(impl_->root);
    }
    for (const auto& id : impl_->dirty) {
      if (impl_->nodes.contains(id)) {
        ++prepared_layout_nodes;
        if (auto status = PrepareLayoutNode(*engine, impl_->nodes, id, impl_->root, requested_width,
                                            typed, callback, context);
            !status.ok()) {
          return EncodeLayoutError(status.message());
        }
      }
    }
    impl_->dirty.clear();
    LayoutResult result;
    ++layout_requests;
    if (auto status = engine->Layout(impl_->root, {requested_width, NAN}, &result); !status.ok()) {
      return EncodeLayoutError(status.message());
    }
    layout = std::move(result);
    width = requested_width;
    layout_valid = true;
  }
  if (impl_->collect_painting && (impl_->paint_dirty || layout_changed)) {
    auto next = painting::FlattenViews(impl_->nodes, impl_->root, layout);
    impl_->pending.mutations = painting::FlattenedDiff(impl_->previous, next);
    impl_->next_paint = std::move(next);
    impl_->paint_dirty = false;
  }
  auto snapshot = emit_snapshot ? EncodeLayoutSnapshot(impl_->nodes, layout, data_revision) : "{}";
  impl_->painting_ready = true;
  return snapshot;
}
}  // namespace templatex
