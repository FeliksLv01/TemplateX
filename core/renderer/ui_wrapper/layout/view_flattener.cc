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
    case ComponentType::kRichText:
    case ComponentType::kText:
    case ComponentType::kButton:
    case ComponentType::kDivider:
    case ComponentType::kSwitch:
    case ComponentType::kSlider:
    case ComponentType::kTabs:
    case ComponentType::kCheckBox:
    case ComponentType::kTextField:
      return true;
    default:
      return false;
  }
}

struct Bounds {
  double left;
  double top;
  double right;
  double bottom;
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
         data.long_press_action.empty() && !data.layout.display_none && !data.disabled &&
         data.opacity == 1;
}

const Value::Object& CreationDefaults(ComponentType type, PropertyDomain domain) {
  // Native generated painters initialize these same resolved values.
  static const auto defaults = [] {
    std::map<ComponentType, std::pair<Value::Object, Value::Object>> result;
    for (auto t :
         {ComponentType::kView, ComponentType::kRow, ComponentType::kColumn, ComponentType::kList,
          ComponentType::kScroll, ComponentType::kCard, ComponentType::kImage, ComponentType::kText,
          ComponentType::kRichText, ComponentType::kSlider, ComponentType::kSwitch,
          ComponentType::kDivider, ComponentType::kTabs, ComponentType::kButton,
          ComponentType::kCheckBox, ComponentType::kTextField}) {
      ElementData data;
      data.type = t;
      result.emplace(t, std::make_pair(data.Props(), data.Style()));
    }
    return result;
  }();
  static const Value::Object empty;
  auto it = defaults.find(type);
  if (it == defaults.end()) {
    return empty;
  }
  return domain == PropertyDomain::kStyle ? it->second.second : it->second.first;
}

void DiffProperties(MutationBatch& batch, const std::string& id, PropertyDomain domain,
                    const Value::Object* old, const Value::Object& next, ComponentType type) {
  for (const auto& [name, value] : next) {
    if (old) {
      auto it = old->find(name);
      if (it != old->end() && it->second == value) {
        continue;
      }
    }
    batch.emplace_back(SetProperty{id, domain, name, value});
  }
  if (!old) {
    return;
  }
  const auto& defaults = CreationDefaults(type, domain);
  for (const auto& [name, value] : *old) {
    if (next.contains(name)) {
      continue;
    }
    auto reset = defaults.find(name);
    batch.emplace_back(SetProperty{
        id, domain, name, reset == defaults.end() ? std::nullopt : std::optional(reset->second)});
  }
}

// The longest increasing subsequence of old sibling indices is exactly the
// largest set of surviving edges we can leave attached in the new order.
void KeepOrderedEdges(size_t parent, const FlattenedNode& next_parent,
                      const FlattenedTree& previous, const std::vector<size_t>& old_indices,
                      std::vector<uint8_t>& kept, std::vector<size_t>& tails,
                      std::vector<size_t>& predecessor) {
  tails.clear();
  for (auto index : next_parent.children) {
    auto old = old_indices[index];
    if (old == kNoParent || previous.nodes[old].parent != parent) {
      continue;
    }
    auto position = [&](size_t child) { return previous.nodes[old_indices[child]].sibling_index; };
    auto pos = std::lower_bound(tails.begin(), tails.end(), position(index),
                                [&](size_t child, size_t rank) { return position(child) < rank; });
    if (pos != tails.begin()) {
      predecessor[index] = *(pos - 1);
    }
    if (pos == tails.end()) {
      tails.push_back(index);
    } else {
      *pos = index;
    }
  }
  if (!tails.empty()) {
    for (size_t i = tails.back(); i != kNoParent; i = predecessor[i]) {
      kept[i] = true;
    }
  }
}
}  // namespace

void RecordPaintProperty(LayoutNode& node, const SetProperty& property,
                         const PropertyDefinition* definition) {
  const auto& name = property.name;
  if (property.domain == PropertyDomain::kStyle && HasNativePainter(node.data.type)) {
    static const std::set<std::string_view> layout_only = {
        "width",     "height",      "minWidth",      "maxWidth", "minHeight",
        "maxHeight", "aspectRatio", "flexDirection", "flexGrow", "flexShrink",
        "position",  "top",         "right",         "bottom",   "left"};
    if (layout_only.contains(name) || (definition && definition->id == PropertyId::kGap &&
                                       node.data.type != ComponentType::kList)) {
      return;
    }
  }
  auto& values = property.domain == PropertyDomain::kStyle ? node.style : node.props;
  const auto& defaults = CreationDefaults(node.data.type, property.domain);
  auto baseline = defaults.find(name);
  if (property.value && (baseline == defaults.end() || baseline->second != *property.value)) {
    values.insert_or_assign(name, *property.value);
  } else {
    values.erase(name);
  }
}

FlattenedTree FlattenViews(const LayoutNodes& nodes, const std::string& root,
                           const LayoutResult& layout) {
  std::unordered_map<std::string_view, size_t> frames;
  frames.reserve(layout.frames.size());
  for (size_t i = 0; i < layout.frames.size(); ++i) {
    frames.emplace(layout.frames[i].component_id, i);
  }
  std::vector<uint8_t> flatten(layout.frames.size());
  auto measure = [&](auto& self, const std::string& id, bool required) -> Bounds {
    const auto& node = *nodes.at(id);
    const auto& data = node.data;
    auto index = frames.at(id);
    const auto& frame = layout.frames[index].frame;
    Bounds bounds{frame.x, frame.y, double(frame.x) + frame.width, double(frame.y) + frame.height,
                  data.border.Get().box_shadow.has_value() || data.type == ComponentType::kCard ||
                      !HasNativePainter(data.type)};
    const auto own = bounds;
    // Scroll content size and virtual list row identity use direct child frames.
    bool keep_children = data.type == ComponentType::kScroll ||
                         (data.type == ComponentType::kList && data.virtual_list);
    for (const auto& child : node.children) {
      bounds.Include(self(self, child, keep_children));
    }
    constexpr double kEpsilon = 1e-3;
    bool inside = bounds.left >= own.left - kEpsilon && bounds.top >= own.top - kEpsilon &&
                  bounds.right <= own.right + kEpsilon && bounds.bottom <= own.bottom + kEpsilon;
    // Native hit testing also consults ancestor bounds for visible overflow.
    if (!required && CanFlatten(data) && inside &&
        (data.overflow == Overflow::kVisible || !bounds.casts_shadow)) {
      flatten[index] = true;
    }
    return bounds;
  };
  measure(measure, root, true);
  FlattenedTree tree;
  tree.nodes.reserve(nodes.size());
  tree.indices.reserve(nodes.size());
  auto visit = [&](auto& self, const std::string& id, size_t parent, Rect origin) -> void {
    const auto& source = nodes.at(id);
    auto frame_index = frames.at(id);
    if (!flatten[frame_index]) {
      auto frame = layout.frames[frame_index].frame;
      auto relative = frame;
      size_t index = tree.nodes.size();
      size_t sibling = 0;
      if (parent != kNoParent) {
        relative.x -= origin.x;
        relative.y -= origin.y;
        auto& children = tree.nodes[parent].children;
        sibling = children.size();
        children.push_back(index);
      }
      tree.indices.emplace(source->id, index);
      tree.nodes.push_back({source, parent, sibling, {}, relative});
      parent = index;
      origin = frame;
    }
    for (const auto& child : source->children) {
      self(self, child, parent, origin);
    }
  };
  visit(visit, root, kNoParent, {});
  return tree;
}

MutationBatch FlattenedDiff(const FlattenedTree& previous, const FlattenedTree& next) {
  MutationBatch batch;
  std::vector<size_t> old_indices(next.nodes.size(), kNoParent);
  std::vector<size_t> new_indices(previous.nodes.size(), kNoParent);
  std::vector<uint8_t> kept(next.nodes.size());
  for (size_t i = 0; i < next.nodes.size(); ++i) {
    const auto& source = *next.nodes[i].source;
    auto old = previous.indices.find(source.id);
    if (old != previous.indices.end() &&
        previous.nodes[old->second].source->generation == source.generation) {
      old_indices[i] = old->second;
      new_indices[old->second] = i;
    }
  }
  std::vector<size_t> tails;
  std::vector<size_t> predecessor(next.nodes.size(), kNoParent);
  for (size_t i = 0; i < next.nodes.size(); ++i) {
    if (old_indices[i] != kNoParent && !next.nodes[i].children.empty()) {
      KeepOrderedEdges(old_indices[i], next.nodes[i], previous, old_indices, kept, tails,
                       predecessor);
    }
  }
  for (size_t i = 0; i < previous.nodes.size(); ++i) {
    const auto& node = previous.nodes[i];
    if (node.parent != kNoParent && (new_indices[i] == kNoParent || !kept[new_indices[i]])) {
      batch.emplace_back(RemoveChild{previous.nodes[node.parent].source->id, node.source->id});
    }
  }
  for (size_t i = previous.nodes.size(); i-- > 0;) {
    if (new_indices[i] == kNoParent) {
      batch.emplace_back(DeleteNode{previous.nodes[i].source->id});
    }
  }
  for (size_t i = 0; i < next.nodes.size(); ++i) {
    const auto& source = *next.nodes[i].source;
    const auto& id = source.id;
    const auto* old =
        old_indices[i] == kNoParent ? nullptr : previous.nodes[old_indices[i]].source.get();
    if (old == &source) {
      continue;
    }
    if (!old) {
      batch.emplace_back(CreateNode{id, source.data.type, source.data.custom_type});
    }
    DiffProperties(batch, id, PropertyDomain::kProps, old ? &old->props : nullptr, source.props,
                   source.data.type);
    DiffProperties(batch, id, PropertyDomain::kStyle, old ? &old->style : nullptr, source.style,
                   source.data.type);
    if (old ? old->data.action != source.data.action : !source.data.action.empty()) {
      batch.emplace_back(SetEvent{id, source.data.action});
    }
  }
  const bool root_changed = old_indices.front() != 0;
  if (root_changed) {
    batch.emplace_back(SetRoot{next.nodes.front().source->id});
  }
  for (size_t index = 0; index < next.nodes.size(); ++index) {
    const auto& node = next.nodes[index];
    const auto& id = node.source->id;
    for (auto child : node.children) {
      if (!kept[child]) {
        batch.emplace_back(
            InsertChild{id, next.nodes[child].source->id, next.nodes[child].sibling_index});
      }
    }
    const auto& f = node.relative_frame;
    if (old_indices[index] != kNoParent) {
      const auto& old = previous.nodes[old_indices[index]].relative_frame;
      if (old.x == f.x && old.y == f.y && old.width == f.width && old.height == f.height) {
        continue;
      }
    }
    batch.emplace_back(SetLayout{id, f.x, f.y, f.width, f.height});
  }
  const auto& size = next.nodes.front().relative_frame;
  if (root_changed || previous.nodes.front().relative_frame.width != size.width ||
      previous.nodes.front().relative_frame.height != size.height) {
    batch.emplace_back(SetRootSize{size.width, size.height});
  }
  return batch;
}
}  // namespace templatex::painting
