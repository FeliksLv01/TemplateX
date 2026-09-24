#include "core/renderer/dom/element_manager.h"

#include <functional>
#include <set>
#include <utility>

namespace templatex {

Element* ElementManager::Find(std::string_view id) const {
  auto it = nodes_.find(id);
  return it == nodes_.end() ? nullptr : it->second.get();
}

void ElementManager::ClearDirty() {
  for (auto& [id, node] : nodes_) node->ClearDirty();
}

Status ElementManager::Apply(const std::shared_ptr<Element>& candidate, bool reuse) {
  struct Update {
    std::shared_ptr<Element> target;
    ElementData data;
    Element* parent;
    std::vector<std::shared_ptr<Element>> children;
    bool replace_children = false;
    bool replace_data = false;
  };
  std::vector<Update> updates;
  decltype(nodes_) next;
  std::set<const Element*> visited;
  std::set<const Element*> live;
  for (const auto& [id, node] : nodes_) live.insert(node.get());
  size_t created = 0, reused = 0;
  std::function<Status(const std::shared_ptr<Element>&, Element*, size_t)> prepare =
      [&](const std::shared_ptr<Element>& source, Element* parent, size_t depth) {
    if (!source || source->id.empty() || !visited.insert(source.get()).second || next.contains(source->id))
      return Status::InvalidArgument("invalid or duplicate element");
    if (depth > 32 || next.size() >= 1000) return Status::InvalidArgument("element tree budget exceeded");
    if (live.contains(source.get())) return Status::InvalidArgument("candidate must be detached");
    auto existing = nodes_.find(source->id);
    auto target = source;
    if (reuse && existing != nodes_.end() && existing->second->type == source->type &&
        existing->second->custom_type == source->custom_type) {
      target = existing->second;
      ++reused;
    } else {
      ++created;
    }
    next.emplace(source->id, target);
    Update update{target, *source, parent, {}};
    update.children.reserve(source->children.size());
    for (const auto& child : source->children) {
      auto status = prepare(child, target.get(), depth + 1);
      if (!status.ok()) return status;
      update.children.push_back(next.at(child->id));
    }
    update.replace_children = update.children != target->children;
    update.replace_data = update.data != static_cast<const ElementData&>(*target);
    updates.push_back(std::move(update));
    return Status::Ok();
  };
  if (candidate) {
    auto status = prepare(candidate, nullptr, 0);
    if (!status.ok()) return status;
  }
  const bool root_changed = root_ != (candidate ? next.at(candidate->id) : nullptr);
  // Mark old ancestors before detaching, while that topology is still valid.
  for (const auto& update : updates) {
    if (update.replace_children && live.contains(update.target.get())) update.target->MarkDirty(UpdateScope::kStructure);
  }
  // Detach only changed relationships, before any insertion. Unchanged child
  // lists stay intact. Retain nodes until moves/reparenting have completed.
  for (auto& [id, node] : nodes_) {
    auto retained = next.find(id);
    if (retained == next.end() || retained->second != node) {
      node->parent = nullptr;
      node->children.clear();
    }
  }
  for (auto& update : updates) {
    if (update.replace_children) update.target->children.clear();
  }
  statistics_.removed += nodes_.size() - reused;
  for (auto& update : updates) {
    update.target->parent = update.parent;
    if (update.replace_children) update.target->children = std::move(update.children);
  }
  // All new parent pointers must be installed before propagation. Inverting
  // ancestry can otherwise temporarily form a cycle through old parent links.
  for (auto& update : updates) {
    if (update.replace_data) update.target->UpdateResolvedData(std::move(update.data));
    if (update.replace_children || !live.contains(update.target.get())) update.target->MarkDirty(UpdateScope::kStructure);
  }
  root_ = candidate ? next.at(candidate->id) : nullptr;
  if (root_changed && root_) root_->MarkDirty(UpdateScope::kStructure);
  nodes_ = std::move(next);
  statistics_.created += created;
  statistics_.reused += reused;
  return Status::Ok();
}

}  // namespace templatex
