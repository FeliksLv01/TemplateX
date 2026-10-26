#include "core/renderer/ui_wrapper/layout/layout_context.h"

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <type_traits>

#include "core/base/logging.h"
#include "core/layout/yoga/yoga_layout_engine.h"
#include "core/renderer/dom/element.h"

namespace templatex {
namespace {
namespace json = templatex_rapidjson;
using Writer = json::Writer<json::StringBuffer>;
void WriteValue(Writer& w, const Value& value) {
  if (value.is_null())
    w.Null();
  else if (auto v = std::get_if<bool>(&value.storage()))
    w.Bool(*v);
  else if (auto v = std::get_if<double>(&value.storage()))
    w.Double(*v);
  else if (auto v = std::get_if<std::string>(&value.storage()))
    w.String(v->data(), v->size());
  else if (auto v = std::get_if<Value::Array>(&value.storage())) {
    w.StartArray();
    for (const auto& child : *v) WriteValue(w, child);
    w.EndArray();
  } else {
    w.StartObject();
    for (const auto& [key, child] : std::get<Value::Object>(value.storage())) {
      w.Key(key.data(), key.size());
      WriteValue(w, child);
    }
    w.EndObject();
  }
}
std::string Error(const std::string& message) {
  Log(LogLevel::kError, message);
  json::StringBuffer b;
  Writer w(b);
  w.StartObject();
  w.Key("error");
  w.String(message.data(), message.size());
  w.EndObject();
  return {b.GetString(), b.GetSize()};
}
struct Failure {
  std::string message;
};
void Check(Status status) {
  if (!status.ok()) throw Failure{status.message()};
}
}  // namespace

struct LayoutContext::Impl {
  struct Node {
    ElementData data;
    std::string parent;
    std::vector<std::string> children;
  };
  // Published records are immutable within this runner. Only touched records
  // are copied while validating a batch; failure leaves current records intact.
  std::map<std::string, std::shared_ptr<const Node>, std::less<>> nodes;
  std::string root;
  std::set<std::string> dirty;
  bool rebuild_yoga = false;
  bool collect_painting = false;
  bool painting_ready = false;
  RenderBatch pending;
  std::map<std::string, Rect, std::less<>> painting_frames;
  std::optional<Size> root_size;
};

LayoutContext::LayoutContext(bool collect_painting_operations)
    : engine(std::make_unique<YogaLayoutEngine>()), impl_(std::make_unique<Impl>()) {
  impl_->collect_painting = collect_painting_operations;
}
LayoutContext::~LayoutContext() = default;

RenderBatch LayoutContext::TakeRenderBatch() {
  RenderBatch batch;
  if (impl_->painting_ready) batch.mutations.swap(impl_->pending.mutations);
  impl_->painting_ready = false;
  return batch;
}

Status LayoutContext::Apply(const MutationBatch& mutations) {
  if (mutations.empty()) return Status::Ok();
  auto next = impl_->nodes;
  auto root = impl_->root;
  std::map<std::string, std::shared_ptr<Impl::Node>, std::less<>> edited;
  auto edit = [&](const std::string& id) -> Impl::Node* {
    auto found = next.find(id);
    if (found == next.end()) return nullptr;
    auto existing = edited.find(id);
    if (existing != edited.end()) return existing->second.get();
    auto copy = std::make_shared<Impl::Node>(*found->second);
    next[id] = copy;
    edited[id] = copy;
    return copy.get();
  };
  bool needs_layout = false, structural = false;
  auto dirty = impl_->dirty;
  for (const auto& mutation : mutations) {
    auto status = std::visit(
        [&](const auto& op) -> Status {
          using T = std::decay_t<decltype(op)>;
          if constexpr (std::is_same_v<T, CreateNode>) {
            if (op.id.empty() || next.contains(op.id))
              return Status::InvalidArgument("duplicate or empty create id");
            if (ComponentName(op.type).empty() && op.type != ComponentType::kCustom)
              return Status::InvalidArgument("invalid node type");
            auto node = std::make_shared<Impl::Node>();
            node->data.type = op.type;
            node->data.custom_type = op.custom_type;
            next.emplace(op.id, node);
            edited.emplace(op.id, node);
            structural = true;
            dirty.insert(op.id);
          } else if constexpr (std::is_same_v<T, SetProperty>) {
            auto* node = edit(op.id);
            if (!node) return Status::InvalidArgument("property node missing");
            auto status = node->data.ApplyProperty(op.domain, op.name, op.value);
            if (!status.ok()) return status;
            const auto* property = FindProperty(node->data.type, op.domain, op.name);
            if ((property && AffectsLayout(property->scope)) ||
                (op.domain == PropertyDomain::kStyle && op.name == "flexDirection")) {
              needs_layout = true;
              dirty.insert(op.id);
            }
          } else if constexpr (std::is_same_v<T, SetEvent>) {
            auto* node = edit(op.id);
            if (!node) return Status::InvalidArgument("event node missing");
            node->data.action = op.handle;
          } else if constexpr (std::is_same_v<T, RemoveChild>) {
            auto* parent = edit(op.parent);
            auto* child = edit(op.child);
            if (!parent || !child || child->parent != op.parent)
              return Status::InvalidArgument("remove relationship missing");
            auto found = std::find(parent->children.begin(), parent->children.end(), op.child);
            if (found == parent->children.end())
              return Status::InvalidArgument("remove child missing");
            parent->children.erase(found);
            child->parent.clear();
            structural = true;
          } else if constexpr (std::is_same_v<T, InsertChild>) {
            auto* parent = edit(op.parent);
            auto* child = edit(op.child);
            if (!parent || !child || parent == child || !child->parent.empty() ||
                op.index > parent->children.size())
              return Status::InvalidArgument("invalid insert relationship");
            parent->children.insert(parent->children.begin() + op.index, op.child);
            child->parent = op.parent;
            structural = true;
          } else if constexpr (std::is_same_v<T, DeleteNode>) {
            auto found = next.find(op.id);
            if (found == next.end() || !found->second->parent.empty() ||
                !found->second->children.empty())
              return Status::InvalidArgument("delete requires a detached leaf");
            next.erase(found);
            edited.erase(op.id);
            dirty.erase(op.id);
            if (root == op.id) root.clear();
            structural = true;
          } else if constexpr (std::is_same_v<T, SetRoot>) {
            if (!root.empty()) dirty.insert(root);
            if (!op.id.empty()) dirty.insert(op.id);
            root = op.id;
            structural = true;
          } else {
            return Status::InvalidArgument("layout output is not an engine mutation");
          }
          return Status::Ok();
        },
        mutation);
    if (!status.ok()) return status;
  }
  if (structural) {
    if (next.size() > 1000) return Status::InvalidArgument("layout node budget exceeded");
    std::set<std::string> visited;
    std::function<Status(const std::string&, const std::string&, size_t)> validate =
        [&](const std::string& id, const std::string& parent, size_t depth) {
          auto found = next.find(id);
          if (found == next.end() || depth > 32 || !visited.insert(id).second ||
              found->second->parent != parent)
            return Status::InvalidArgument("invalid layout hierarchy");
          for (const auto& child : found->second->children) {
            auto status = validate(child, id, depth + 1);
            if (!status.ok()) return status;
          }
          return Status::Ok();
        };
    if (!root.empty()) {
      auto status = validate(root, {}, 0);
      if (!status.ok()) return status;
    }
    if (visited.size() != next.size()) return Status::InvalidArgument("unattached layout node");
  }
  // Apply validated relationships directly to the persistent Yoga tree. Style
  // and measurement inputs are prepared only for dirty nodes at layout time.
  if (!impl_->rebuild_yoga)
    for (const auto& mutation : mutations) {
      auto status = std::visit(
          [&](const auto& op) -> Status {
            using T = std::decay_t<decltype(op)>;
            if constexpr (std::is_same_v<T, CreateNode>) {
              ComponentNode node;
              node.id = op.id;
              node.type = op.type;
              node.custom_type = op.custom_type;
              return engine->UpdateNode(node);
            } else if constexpr (std::is_same_v<T, RemoveChild>)
              return engine->RemoveChild(op.parent, op.child);
            else if constexpr (std::is_same_v<T, InsertChild>)
              return engine->InsertChild(op.parent, op.child, op.index);
            else if constexpr (std::is_same_v<T, DeleteNode>)
              engine->DestroyNode(op.id);
            return Status::Ok();
          },
          mutation);
      if (!status.ok()) {
        impl_->rebuild_yoga = true;
        layout_valid = false;
        return status;
      }
    }
  impl_->nodes = std::move(next);
  impl_->root = std::move(root);
  impl_->dirty = std::move(dirty);
  if (needs_layout || structural) layout_valid = false;
  if (impl_->collect_painting) {
    impl_->painting_ready = false;
    impl_->pending.mutations.insert(impl_->pending.mutations.end(), mutations.begin(),
                                    mutations.end());
    for (const auto& mutation : mutations) {
      if (const auto* removed = std::get_if<DeleteNode>(&mutation))
        impl_->painting_frames.erase(removed->id);
      if (std::holds_alternative<SetRoot>(mutation)) impl_->root_size.reset();
    }
  }
  applied_mutations += mutations.size();
  return Status::Ok();
}

std::string LayoutContext::Render(float requested_width, TextMeasureCallback callback,
                                  void* context, uint64_t data_revision, bool emit_snapshot) {
  impl_->painting_ready = false;
  try {
    if (!std::isfinite(requested_width) || requested_width < 160 || requested_width > 4096)
      return Error("width must be in [160,4096]");
    if (impl_->root.empty()) return Error("no template loaded");
    if (measure != callback || measure_context != context) {
      impl_->rebuild_yoga = true;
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
        for (const auto& [id, record] : impl_->nodes)
          for (size_t i = 0; i < record->children.size(); ++i)
            Check(engine->InsertChild(id, record->children[i], i));
        impl_->rebuild_yoga = false;
      }
      if (width != requested_width) impl_->dirty.insert(impl_->root);
      auto prepare = [&](const std::string& id) {
        ++prepared_layout_nodes;
        const auto& record = *impl_->nodes.at(id);
        const auto& data = record.data;
        ComponentNode node;
        node.id = id;
        node.type = data.type;
        node.custom_type = data.custom_type;
        node.layout = data.layout;
        node.layout.scroll_container = data.type == ComponentType::kScroll;
        if (!record.parent.empty() &&
            impl_->nodes.at(record.parent)->data.type == ComponentType::kScroll)
          node.layout.flex_shrink = 0;
        if (data.type == ComponentType::kText || data.type == ComponentType::kTextField) {
          if (!callback && !node.layout.height)
            throw Failure{"auto-height Text requires platform text measurer"};
          if (callback) {
            json::StringBuffer b;
            Writer w(b);
            w.StartObject();
            w.Key("text");
            if (data.type == ComponentType::kTextField)
              w.String(" ");
            else
              w.String(data.text.data(), data.text.size());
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
          if (!node.layout.width) node.layout.width = requested_width;
          if (node.layout.aspect_ratio && !node.layout.height)
            node.layout.height = *node.layout.width / *node.layout.aspect_ratio;
        }
        return node;
      };
      for (const auto& id : impl_->dirty)
        if (impl_->nodes.contains(id)) Check(engine->UpdateNode(prepare(id)));
      impl_->dirty.clear();
      LayoutResult result;
      ++layout_requests;
      Check(engine->Layout(impl_->root, {requested_width, NAN}, &result));
      layout = std::move(result);
      width = requested_width;
      layout_valid = true;
    }
    if (impl_->collect_painting && layout_changed) {
      std::map<std::string, Rect, std::less<>> absolute;
      for (const auto& frame : layout.frames) absolute.emplace(frame.component_id, frame.frame);
      for (const auto& frame : layout.frames) {
        auto relative = frame.frame;
        const auto& parent = impl_->nodes.at(frame.component_id)->parent;
        if (!parent.empty()) {
          const auto& origin = absolute.at(parent);
          relative.x -= origin.x;
          relative.y -= origin.y;
        }
        auto previous = impl_->painting_frames.find(frame.component_id);
        if (previous == impl_->painting_frames.end() || previous->second.x != relative.x ||
            previous->second.y != relative.y || previous->second.width != relative.width ||
            previous->second.height != relative.height) {
          impl_->pending.mutations.emplace_back(SetLayout{
              frame.component_id, relative.x, relative.y, relative.width, relative.height});
          impl_->painting_frames.insert_or_assign(frame.component_id, relative);
        }
      }
      const auto& root_frame = absolute.at(impl_->root);
      if (!impl_->root_size || impl_->root_size->width != root_frame.width ||
          impl_->root_size->height != root_frame.height) {
        impl_->pending.mutations.emplace_back(SetRootSize{root_frame.width, root_frame.height});
        impl_->root_size = Size{root_frame.width, root_frame.height};
      }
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
      if (e.type == ComponentType::kCustom) {
        w.Key("props");
        WriteValue(w, Value(e.custom_props));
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
