#include "core/renderer/ui_wrapper/layout/view_flattener.h"

#include <algorithm>
#include <set>

namespace templatex::painting {
namespace {
// Registered platform components receive raw component input, including styles.
bool HasNativePainter(ComponentType type) {
  switch (type) {
    case ComponentType::kView:
    case ComponentType::kRow:
    case ComponentType::kColumn:
    case ComponentType::kList:
    case ComponentType::kScroll:
    case ComponentType::kCard:
    case ComponentType::kImage:
    case ComponentType::kText:
    case ComponentType::kButton:
    case ComponentType::kCheckBox:
    case ComponentType::kTextField:
      return true;
    default:
      return false;
  }
}

struct Bounds {
  double left, top, right, bottom;
  bool casts_shadow;
  void Include(const Bounds& other) {
    left = std::min(left, other.left);
    top = std::min(top, other.top);
    right = std::max(right, other.right);
    bottom = std::max(bottom, other.bottom);
    casts_shadow |= other.casts_shadow;
  }
};

bool CanFlatten(const ElementData& data) {
  return (data.type == ComponentType::kView || data.type == ComponentType::kRow ||
          data.type == ComponentType::kColumn) &&
         data.background_color.empty() &&
         (!data.border.HasValue() || data.border.Get() == BorderData{}) && data.action.empty() &&
         !data.layout.display_none && !data.disabled && data.opacity == 1;
}

const Value::Object& CreationDefaults(ComponentType type, PropertyDomain domain) {
  // Native generated painters initialize these same resolved values.
  static const auto defaults = [] {
    std::map<ComponentType, std::pair<Value::Object, Value::Object>> result;
    for (auto t :
         {ComponentType::kView, ComponentType::kRow, ComponentType::kColumn, ComponentType::kList,
          ComponentType::kScroll, ComponentType::kCard, ComponentType::kImage, ComponentType::kText,
          ComponentType::kButton, ComponentType::kCheckBox, ComponentType::kTextField}) {
      ElementData data;
      data.type = t;
      result.emplace(t, std::make_pair(data.Props(), data.Style()));
    }
    return result;
  }();
  static const Value::Object empty;
  auto it = defaults.find(type);
  if (it == defaults.end()) return empty;
  return domain == PropertyDomain::kStyle ? it->second.second : it->second.first;
}

void DiffProperties(MutationBatch& batch, const std::string& id, PropertyDomain domain,
                    const Value::Object* old, const Value::Object& next, ComponentType type) {
  for (const auto& [name, value] : next) {
    if (old) {
      auto it = old->find(name);
      if (it != old->end() && it->second == value) continue;
    }
    batch.emplace_back(SetProperty{id, domain, name, value});
  }
  if (!old) return;
  const auto& defaults = CreationDefaults(type, domain);
  for (const auto& [name, value] : *old) {
    if (next.contains(name)) continue;
    auto reset = defaults.find(name);
    batch.emplace_back(SetProperty{
        id, domain, name, reset == defaults.end() ? std::nullopt : std::optional(reset->second)});
  }
}

// The longest increasing subsequence of old sibling indices is exactly the
// largest set of surviving edges we can leave attached in the new order.
void KeepOrderedEdges(const FlattenedNode& parent, const FlattenedNode& next_parent,
                      const FlattenedTree& previous, const FlattenedTree& next,
                      std::set<std::string>& kept) {
  std::map<std::string, size_t> indices;
  for (size_t i = 0; i < parent.children.size(); ++i) indices[parent.children[i]] = i;
  std::vector<size_t> tails, predecessor(parent.children.size(), parent.children.size());
  for (const auto& id : next_parent.children) {
    auto old = indices.find(id);
    if (old == indices.end() ||
        previous.nodes.at(id).source->generation != next.nodes.at(id).source->generation)
      continue;
    auto pos = std::lower_bound(tails.begin(), tails.end(), old->second);
    if (pos != tails.begin()) predecessor[old->second] = *(pos - 1);
    if (pos == tails.end())
      tails.push_back(old->second);
    else
      *pos = old->second;
  }
  if (!tails.empty())
    for (size_t i = tails.back(); i < parent.children.size(); i = predecessor[i])
      kept.insert(parent.children[i]);
}
}  // namespace

void RecordPaintProperty(LayoutNode& node, const SetProperty& property) {
  const auto& name = property.name;
  if (property.domain == PropertyDomain::kStyle && HasNativePainter(node.data.type)) {
    static const std::set<std::string_view> layout_only = {
        "width",     "height",      "minWidth",      "maxWidth", "minHeight",
        "maxHeight", "aspectRatio", "flexDirection", "flexGrow", "flexShrink",
        "position",  "top",         "right",         "bottom",   "left"};
    if (layout_only.contains(name) || (name == "gap" && node.data.type != ComponentType::kList))
      return;
  }
  auto& values = property.domain == PropertyDomain::kStyle ? node.style : node.props;
  const auto& defaults = CreationDefaults(node.data.type, property.domain);
  auto baseline = defaults.find(name);
  if (property.value && (baseline == defaults.end() || baseline->second != *property.value))
    values.insert_or_assign(name, *property.value);
  else
    values.erase(name);
}

FlattenedTree FlattenViews(const LayoutNodes& nodes, const std::string& root,
                           const LayoutResult& layout) {
  std::map<std::string, Rect> absolute;
  for (const auto& frame : layout.frames) absolute.emplace(frame.component_id, frame.frame);
  std::set<std::string> flatten;
  auto measure = [&](auto& self, const std::string& id, bool required) -> Bounds {
    const auto& node = *nodes.at(id);
    const auto& data = node.data;
    const auto frame = absolute.at(id);
    Bounds bounds{frame.x, frame.y, double(frame.x) + frame.width, double(frame.y) + frame.height,
                  data.border.Get().box_shadow.has_value() || data.type == ComponentType::kCard ||
                      !HasNativePainter(data.type)};
    const auto own = bounds;
    // Scroll content size and virtual list row identity use direct child frames.
    bool keep_children = data.type == ComponentType::kScroll ||
                         (data.type == ComponentType::kList && data.virtual_list);
    for (const auto& child : node.children) bounds.Include(self(self, child, keep_children));
    constexpr double epsilon = 1e-3;
    bool inside = bounds.left >= own.left - epsilon && bounds.top >= own.top - epsilon &&
                  bounds.right <= own.right + epsilon && bounds.bottom <= own.bottom + epsilon;
    // Native hit testing also consults ancestor bounds for visible overflow.
    if (!required && CanFlatten(data) && inside &&
        (data.overflow == "visible" || !bounds.casts_shadow))
      flatten.insert(id);
    return bounds;
  };
  measure(measure, root, true);
  FlattenedTree tree;
  auto visit = [&](auto& self, const std::string& id, const std::string& parent) -> void {
    const auto& source = nodes.at(id);
    bool retained = !flatten.contains(id);
    if (retained) {
      Rect frame = absolute.at(id);
      if (!parent.empty()) {
        auto origin = absolute.at(parent);
        frame.x -= origin.x;
        frame.y -= origin.y;
        tree.nodes.at(parent).children.push_back(id);
      }
      tree.nodes.emplace(id, FlattenedNode{source, parent, {}, frame});
      tree.preorder.push_back(id);
    }
    for (const auto& child : source->children) self(self, child, retained ? id : parent);
  };
  visit(visit, root, {});
  return tree;
}

MutationBatch FlattenedDiff(const FlattenedTree& previous, const FlattenedTree& next) {
  MutationBatch batch;
  std::set<std::string> kept;
  auto survives = [&](const std::string& id) {
    auto old = previous.nodes.find(id);
    auto current = next.nodes.find(id);
    return old != previous.nodes.end() && current != next.nodes.end() &&
           old->second.source->generation == current->second.source->generation;
  };
  for (const auto& [id, parent] : previous.nodes)
    if (!parent.children.empty() && survives(id))
      KeepOrderedEdges(parent, next.nodes.at(id), previous, next, kept);
  for (const auto& [id, node] : previous.nodes)
    if (!node.parent.empty() && !kept.contains(id))
      batch.emplace_back(RemoveChild{node.parent, id});
  for (auto it = previous.preorder.rbegin(); it != previous.preorder.rend(); ++it)
    if (!survives(*it)) batch.emplace_back(DeleteNode{*it});
  for (const auto& id : next.preorder) {
    const auto& source = *next.nodes.at(id).source;
    const auto* old = survives(id) ? previous.nodes.at(id).source.get() : nullptr;
    if (old == &source) continue;
    if (!old) batch.emplace_back(CreateNode{id, source.data.type, source.data.custom_type});
    DiffProperties(batch, id, PropertyDomain::kProps, old ? &old->props : nullptr, source.props,
                   source.data.type);
    DiffProperties(batch, id, PropertyDomain::kStyle, old ? &old->style : nullptr, source.style,
                   source.data.type);
    if (old ? old->data.action != source.data.action : !source.data.action.empty())
      batch.emplace_back(SetEvent{id, source.data.action});
  }
  const auto& root = next.preorder.front();
  bool root_changed =
      previous.preorder.empty() || previous.preorder.front() != root || !survives(root);
  if (root_changed) batch.emplace_back(SetRoot{root});
  for (const auto& id : next.preorder) {
    const auto& node = next.nodes.at(id);
    for (size_t i = 0; i < node.children.size(); ++i)
      if (!kept.contains(node.children[i]))
        batch.emplace_back(InsertChild{id, node.children[i], i});
    const auto& f = node.relative_frame;
    if (survives(id)) {
      const auto& old = previous.nodes.at(id).relative_frame;
      if (old.x == f.x && old.y == f.y && old.width == f.width && old.height == f.height) continue;
    }
    batch.emplace_back(SetLayout{id, f.x, f.y, f.width, f.height});
  }
  const auto& size = next.nodes.at(root).relative_frame;
  if (root_changed || previous.nodes.at(root).relative_frame.width != size.width ||
      previous.nodes.at(root).relative_frame.height != size.height)
    batch.emplace_back(SetRootSize{size.width, size.height});
  return batch;
}
}  // namespace templatex::painting
