#include "core/renderer/ui_wrapper/layout/layout_context.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include "core/base/logging.h"
#include "core/layout/yoga/yoga_layout_engine.h"
#include "core/renderer/ui_wrapper/layout/view_flattener.h"
#include "core/value/json_value.h"

namespace templatex {
namespace {
namespace json = templatex_rapidjson;
using Writer = json::Writer<json::StringBuffer>;

std::string Error(const std::string& message) {
  Log(LogLevel::kError, message);
  return EncodeErrorJson(message);
}

struct Failure {
  std::string message;
};

void Check(Status status) {
  if (!status.ok()) {
    throw Failure{status.message()};
  }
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
                     if (impl_->collect_painting) {
                       painting::RecordPaintProperty(*node, op);
                     }
                     const auto* property = FindProperty(node->data.type, op.domain, op.name);
                     if ((property && AffectsLayout(property->scope)) ||
                         (op.domain == PropertyDomain::kStyle && op.name == "flexDirection")) {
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
    std::function<Status(const std::string&, const std::string&, size_t)> validate =
        [&](const std::string& id, const std::string& parent, size_t depth) {
          auto found = next.find(id);
          if (found == next.end() || depth > 32 || !visited.insert(id).second ||
              found->second->parent != parent) {
            return Status::InvalidArgument("invalid layout hierarchy");
          }
          for (const auto& child : found->second->children) {
            auto status = validate(child, id, depth + 1);
            if (!status.ok()) {
              return status;
            }
          }
          return Status::Ok();
        };
    if (!root.empty()) {
      auto status = validate(root, {}, 0);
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
    for (const auto& mutation : mutations) {
      auto status =
          std::visit(Overloaded{[&](const CreateNode& op) -> Status {
                                  ComponentNode node;
                                  node.id = op.id;
                                  node.type = op.type;
                                  node.custom_type = op.custom_type;
                                  return engine->UpdateNode(node);
                                },
                                [&](const RemoveChild& op) -> Status {
                                  return engine->RemoveChild(op.parent, op.child);
                                },
                                [&](const InsertChild& op) -> Status {
                                  return engine->InsertChild(op.parent, op.child, op.index);
                                },
                                [&](const DeleteNode& op) -> Status {
                                  engine->DestroyNode(op.id);
                                  return Status::Ok();
                                },
                                [](const auto&) { return Status::Ok(); }},
                     mutation);
      if (!status.ok()) {
        impl_->rebuild_yoga = true;
        layout_valid = false;
        return status;
      }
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
  try {
    if (!std::isfinite(requested_width) || requested_width < 160 || requested_width > 4096) {
      return Error("width must be in [160,4096]");
    }
    if (impl_->root.empty()) {
      return Error("no template loaded");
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
        for (const auto& [id, record] : impl_->nodes) {
          ComponentNode node;
          node.id = id;
          node.type = record->data.type;
          node.custom_type = record->data.custom_type;
          Check(engine->UpdateNode(node));
          impl_->dirty.insert(id);
        }
        for (const auto& [id, record] : impl_->nodes) {
          for (size_t i = 0; i < record->children.size(); ++i) {
            Check(engine->InsertChild(id, record->children[i], i));
          }
        }
        impl_->rebuild_yoga = false;
      }
      if (width != requested_width) {
        impl_->dirty.insert(impl_->root);
      }
      auto prepare = [&](const std::string& id) {
        ++prepared_layout_nodes;
        const auto& record = *impl_->nodes.at(id);
        const auto& data = record.data;
        std::shared_ptr<const TextMeasureInput> text_input;
        ComponentNode node;
        node.id = id;
        node.type = data.type;
        node.custom_type = data.custom_type;
        node.layout = data.layout;
        node.layout.scroll_container = data.type == ComponentType::kScroll;
        if (!record.parent.empty()) {
          const auto& parent_data = impl_->nodes.at(record.parent)->data;
          if (parent_data.type == ComponentType::kScroll) {
            node.layout.flex_shrink = 0;
          } else if (parent_data.type == ComponentType::kTabs) {
            const float bar_h = static_cast<float>(parent_data.Controls().tab_bar_height);
            node.layout.absolute = true;
            node.layout.inset = {bar_h, 0.0f, 0.0f, 0.0f};
          } else if (parent_data.type == ComponentType::kList && parent_data.span_count > 1 &&
                     parent_data.list_orientation == "vertical" && !node.layout.width) {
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
                std::max(1.0f, list_w - parent_data.layout.padding * 2.0f -
                                   parent_data.layout.border[1] - parent_data.layout.border[3]);
            if (is_full_span) {
              node.layout.width = inner_w;
            } else {
              const float cols = static_cast<float>(parent_data.span_count);
              const float col_w =
                  std::max(1.0f, (inner_w - parent_data.layout.gap * (cols - 1.0f)) / cols);
              node.layout.width = col_w;
            }
          }
        }
        if (data.type == ComponentType::kRichText || data.type == ComponentType::kText ||
            data.type == ComponentType::kTextField) {
          if (!typed && !callback && !node.layout.height) {
            throw Failure{"auto-height Text requires platform text measurer"};
          }
          if (typed) {
            const bool field = data.type == ComponentType::kTextField;
            const uint8_t alignment = data.text_align == "center"  ? TXTextCenter
                                      : data.text_align == "right" ? TXTextRight
                                                                   : TXTextLeft;
            const bool rich = data.type == ComponentType::kRichText;
            json::StringBuffer buffer;
            if (rich) {
              Writer writer(buffer);
              WriteJsonValue(writer, data.RichSpans().Snapshot());
            }
            text_input = std::make_shared<TextMeasureInput>(
                TextMeasureInput{rich    ? buffer.GetString()
                                 : field ? " "
                                         : data.text,
                                 data.font_size, data.font_weight, field ? 1 : data.max_lines,
                                 alignment, data.line_height, data.letter_spacing, rich});
            node.measure = [typed, context, text_input](float w, MeasureMode wm, float h,
                                                        MeasureMode hm) {
              const auto& input = *text_input;
              const TXTextMeasureSpec spec{
                  input.text.data(), input.text.size(),    input.font_size,
                  input.font_weight, input.max_lines,      input.text_align,
                  input.line_height, input.letter_spacing, input.rich};
              MeasuredSize size{NAN, NAN};
              typed(context, &spec, w, static_cast<int>(wm), h, static_cast<int>(hm), &size.width,
                    &size.height);
              return size;
            };
          } else if (callback) {
            json::StringBuffer b;
            Writer w(b);
            w.StartObject();
            if (data.type == ComponentType::kRichText) {
              w.Key("spans");
              WriteJsonValue(w, data.RichSpans().Snapshot());
            }
            w.Key("text");
            if (data.type == ComponentType::kTextField) {
              w.String(" ");
            } else {
              w.String(data.text.data(), data.text.size());
            }
            w.Key("fontSize");
            w.Double(data.font_size);
            w.Key("fontWeight");
            w.Int(data.font_weight);
            w.Key("maxLines");
            w.Int(data.type == ComponentType::kTextField ? 1 : data.max_lines);
            w.Key("textAlign");
            w.String(data.text_align.data(), data.text_align.size());
            w.Key("lineHeight");
            w.Double(data.line_height);
            w.Key("letterSpacing");
            w.Double(data.letter_spacing);
            w.EndObject();
            std::string request(b.GetString(), b.GetSize());
            node.measure_input = request;
            node.measure = [callback, context, request](float w, MeasureMode wm, float h,
                                                        MeasureMode hm) {
              MeasuredSize size{NAN, NAN};
              callback(context, request.c_str(), w, static_cast<int>(wm), h, static_cast<int>(hm),
                       &size.width, &size.height);
              return size;
            };
          }
        }
        if (id == impl_->root) {
          if (!node.layout.width) {
            node.layout.width = requested_width;
          }
          if (node.layout.aspect_ratio && !node.layout.height) {
            node.layout.height = *node.layout.width / *node.layout.aspect_ratio;
          }
        }
        return engine->UpdateNode(node, std::move(text_input));
      };
      for (const auto& id : impl_->dirty) {
        if (impl_->nodes.contains(id)) {
          Check(prepare(id));
        }
      }
      impl_->dirty.clear();
      LayoutResult result;
      ++layout_requests;
      Check(engine->Layout(impl_->root, {requested_width, NAN}, &result));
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
    if (!emit_snapshot) {
      impl_->painting_ready = true;
      return "{}";
    }
    // Compatibility output for the current flat platform renderers. This is an
    // encoding of retained Layout records, never input to node reconciliation.
    json::StringBuffer b;
    Writer w(b);
    w.StartObject();
    w.Key("revision");
    w.Uint64(data_revision);
    w.Key("height");
    w.Double(layout.frames.front().frame.height);
    w.Key("nodes");
    w.StartArray();
    for (const auto& frame : layout.frames) {
      const auto& e = impl_->nodes.at(frame.component_id)->data;
      const auto& f = frame.frame;
      const auto type = e.type == ComponentType::kCustom ? std::string_view(e.custom_type)
                                                         : ComponentName(e.type);
      w.StartObject();
      w.Key("id");
      w.String(frame.component_id.data(), frame.component_id.size());
      w.Key("type");
      w.String(type.data(), type.size());
      w.Key("text");
      w.String(e.text.data(), e.text.size());
      w.Key("action");
      w.String(e.action.data(), e.action.size());
      if (!e.long_press_action.empty()) {
        w.Key("longPressAction");
        w.String(e.long_press_action.data(), e.long_press_action.size());
      }
      w.Key("disabled");
      w.Bool(e.disabled);
      if (e.type == ComponentType::kImage) {
        w.Key("url");
        w.String(e.url.data(), e.url.size());
        w.Key("description");
        w.String(e.description.data(), e.description.size());
        w.Key("fit");
        w.String(e.fit.data(), e.fit.size());
        w.Key("placeholder");
        w.String(e.placeholder.data(), e.placeholder.size());
      }
      if (!e.background_color.empty()) {
        w.Key("backgroundColor");
        w.String(e.background_color.data(), e.background_color.size());
      }
      if (!e.color.empty()) {
        w.Key("color");
        w.String(e.color.data(), e.color.size());
      }
      if (e.type == ComponentType::kSlider || e.type == ComponentType::kSwitch ||
          e.type == ComponentType::kDivider || e.type == ComponentType::kRichText) {
        w.Key("props");
        WriteJsonValue(w, Value(e.Props()));
      }
      if (e.type == ComponentType::kCustom) {
        w.Key("props");
        WriteJsonValue(w, Value(e.custom_props.Get()));
      }
      w.Key("fontSize");
      w.Double(e.font_size);
      w.Key("fontWeight");
      w.Int(e.font_weight);
      w.Key("maxLines");
      w.Int(e.max_lines);
      w.Key("textAlign");
      w.String(e.text_align.data(), e.text_align.size());
      w.Key("lineHeight");
      w.Double(e.line_height);
      w.Key("letterSpacing");
      w.Double(e.letter_spacing);
      w.Key("padding");
      w.Double(e.layout.padding);
      w.Key("x");
      w.Double(f.x);
      w.Key("y");
      w.Double(f.y);
      w.Key("width");
      w.Double(f.width);
      w.Key("height");
      w.Double(f.height);
      w.EndObject();
    }
    w.EndArray();
    w.EndObject();
    impl_->painting_ready = true;
    return {b.GetString(), b.GetSize()};
  } catch (const Failure& error) {
    return Error(error.message);
  } catch (...) {
    layout_valid = false;
    return Error("internal layout failure");
  }
}
}  // namespace templatex
