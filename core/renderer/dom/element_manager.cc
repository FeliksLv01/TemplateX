#include "core/renderer/dom/element_manager.h"

#include <algorithm>
#include <functional>
#include <optional>
#include <set>
#include <utility>

namespace templatex {
namespace {
void AppendProperties(MutationBatch& batch, const std::string& id, const ElementData* before,
                      const ElementData& after) {
  for (auto domain : {PropertyDomain::kProps, PropertyDomain::kStyle}) {
    const size_t start = batch.size();
    after.VisitPropertyChanges(
        domain, before, [&](std::string_view name, std::optional<Value> value) {
          batch.emplace_back(SetProperty{id, domain, std::string(name), std::move(value)});
        });
    // Preserve the historical mutation order: assignments by name, then removals by name.
    std::sort(batch.begin() + start, batch.end(), [](const Mutation& a, const Mutation& b) {
      const auto& left = std::get<SetProperty>(a);
      const auto& right = std::get<SetProperty>(b);
      if (left.value.has_value() != right.value.has_value()) {
        return left.value.has_value();
      }
      return left.name < right.name;
    });
  }
  if ((!before && !after.action.empty()) || (before && before->action != after.action)) {
    batch.emplace_back(SetEvent{id, after.action});
  }
}

void AppendMount(MutationBatch& batch, const Element& root) {
  std::vector<const Element*> order;
  std::function<void(const Element&)> create = [&](const Element& node) {
    order.push_back(&node);
    batch.emplace_back(CreateNode{node.id, node.type, node.custom_type});
    AppendProperties(batch, node.id, nullptr, node);
    for (const auto& child : node.children) {
      create(*child);
    }
  };
  create(root);
  for (const auto* node : order) {
    for (size_t i = 0; i < node->children.size(); ++i) {
      batch.emplace_back(InsertChild{node->id, node->children[i]->id, i});
    }
  }
}
}  // namespace

ElementManager::~ElementManager() {
  for (auto& [id, node] : nodes_) {
    node->handle = 0;
  }
}

Element* ElementManager::Find(std::string_view id) const {
  auto it = nodes_.find(id);
  return it == nodes_.end() ? nullptr : it->second.get();
}

void ElementManager::EditListMetadata(Element& list, size_t position, bool insert, Value metadata) {
  if (!insert && list.list_items.Get().at(position) == metadata) {
    return;
  }
  auto& items = list.list_items.Write();
  if (insert) {
    items.insert(items.begin() + position, std::move(metadata));
  } else {
    items[position] = std::move(metadata);
  }
  list.MarkDirty(UpdateScope::kStructure);
  if (recording_mutations_) {
    pending_mutations_.emplace_back(
        SetProperty{list.id, PropertyDomain::kProps, "listItems", list.list_items.Snapshot()});
  }
}

void ElementManager::ClearDirty() {
  for (auto& [id, node] : nodes_) {
    node->ClearDirty();
  }
}

MutationBatch ElementManager::TakeMutations() {
  if (!recording_mutations_) {
    if (root_) {
      AppendMount(pending_mutations_, *root_);
      pending_mutations_.emplace_back(SetRoot{root_->id});
    }
    recording_mutations_ = true;
  }
  MutationBatch result;
  result.swap(pending_mutations_);
  statistics_.mutations += result.size();
  return result;
}

Status ElementManager::UpdateResolvedData(std::string_view id, ElementData data) {
  auto* node = Find(id);
  if (!node || node->type != data.type || node->custom_type != data.custom_type) {
    return Status::InvalidArgument("property update requires the same node type");
  }
  if (static_cast<const ElementData&>(*node) == data) {
    return Status::Ok();
  }
  if (recording_mutations_) {
    AppendProperties(pending_mutations_, node->id, node, data);
  }
  node->UpdateResolvedData(std::move(data));
  return Status::Ok();
}

Status ElementManager::Apply(const std::shared_ptr<Element>& candidate, bool reuse) {
  return Reconcile(candidate, reuse, nullptr, nullptr);
}

Status ElementManager::ReplaceChildren(std::string_view parent,
                                       const std::vector<std::shared_ptr<Element>>& children) {
  const auto* target = Find(parent);
  if (!target) {
    return Status::InvalidArgument("replacement parent missing");
  }
  return Reconcile(root_, true, target, &children);
}

Status ElementManager::Reconcile(const std::shared_ptr<Element>& candidate, bool reuse,
                                 const Element* replaced_parent,
                                 const std::vector<std::shared_ptr<Element>>* replacement) {
  struct Update {
    std::shared_ptr<Element> target;
    std::optional<ElementData> data;
    Element* parent;
    std::vector<std::shared_ptr<Element>> children;
    bool replace_children = false;
    bool replace_data = false;
  };

  std::vector<Update> updates;
  decltype(nodes_) next;
  std::set<const Element*> visited;
  std::set<const Element*> live;
  for (const auto& [id, node] : nodes_) {
    live.insert(node.get());
  }
  size_t created = 0;
  size_t reused = 0;
  std::function<Status(const std::shared_ptr<Element>&, Element*, size_t)> prepare =
      [&](const std::shared_ptr<Element>& source, Element* parent, size_t depth) {
        if (!source || source->id.empty() || !visited.insert(source.get()).second ||
            next.contains(source->id)) {
          return Status::InvalidArgument("invalid or duplicate element");
        }
        if (depth > 32 || next.size() >= 1000) {
          return Status::InvalidArgument("element tree budget exceeded");
        }
        if (source->handle && !live.contains(source.get())) {
          return Status::InvalidArgument("element already belongs to another manager");
        }
        if (live.contains(source.get()) && !replaced_parent) {
          return Status::InvalidArgument("candidate must be detached");
        }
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
        Update update{
            target,
            live.contains(source.get()) ? std::nullopt : std::optional<ElementData>(*source),
            parent,
            {}};
        const auto& source_children =
            source.get() == replaced_parent ? *replacement : source->children;
        update.children.reserve(source_children.size());
        for (const auto& child : source_children) {
          auto status = prepare(child, target.get(), depth + 1);
          if (!status.ok()) {
            return status;
          }
          update.children.push_back(next.at(child->id));
        }
        update.replace_children = update.children != target->children;
        update.replace_data =
            update.data && *update.data != static_cast<const ElementData&>(*target);
        updates.push_back(std::move(update));
        return Status::Ok();
      };
  if (candidate) {
    auto status = prepare(candidate, nullptr, 0);
    if (!status.ok()) {
      return status;
    }
  }
  const bool root_changed = root_ != (candidate ? next.at(candidate->id) : nullptr);
  if (recording_mutations_) {
    MutationBatch batch;
    // Keep the longest existing sibling subsequence. Only changed edges move;
    // removing every child would invalidate unrelated native measurement caches.
    std::set<const Element*> retained_edges;
    for (const auto& update : updates) {
      if (!live.contains(update.target.get())) {
        continue;
      }
      std::map<const Element*, size_t> positions;
      for (size_t i = 0; i < update.children.size(); ++i) {
        positions.emplace(update.children[i].get(), i);
      }
      std::vector<const Element*> candidates;
      std::vector<size_t> tails;
      std::vector<size_t> tail_indices;
      std::vector<size_t> previous;
      for (const auto& child : update.target->children) {
        auto found = positions.find(child.get());
        if (found == positions.end()) {
          continue;
        }
        auto slot = std::lower_bound(tails.begin(), tails.end(), found->second) - tails.begin();
        previous.push_back(slot ? tail_indices[slot - 1] : static_cast<size_t>(-1));
        candidates.push_back(child.get());
        if (static_cast<size_t>(slot) == tails.size()) {
          tails.push_back(found->second);
          tail_indices.push_back(candidates.size() - 1);
        } else {
          tails[slot] = found->second;
          tail_indices[slot] = candidates.size() - 1;
        }
      }
      if (!tail_indices.empty()) {
        for (size_t i = tail_indices.back(); i != static_cast<size_t>(-1); i = previous[i]) {
          retained_edges.insert(candidates[i]);
        }
      }
    }
    std::vector<const Element*> removed;
    std::function<void(const Element&)> detach = [&](const Element& node) {
      auto found = next.find(node.id);
      const bool retained = found != next.end() && found->second.get() == &node;
      for (const auto& child : node.children) {
        if (!retained || !retained_edges.contains(child.get())) {
          batch.emplace_back(RemoveChild{node.id, child->id});
        }
      }
      for (const auto& child : node.children) {
        detach(*child);
      }
      if (!retained) {
        removed.push_back(&node);
      }
    };
    if (root_) {
      detach(*root_);
    }
    for (const auto* node : removed) {
      batch.emplace_back(DeleteNode{node->id});
    }
    // Update planning is postorder. Reverse it for parent-before-child creation.
    for (auto it = updates.rbegin(); it != updates.rend(); ++it) {
      const bool created = !live.contains(it->target.get());
      if (created) {
        batch.emplace_back(CreateNode{it->target->id, it->data->type, it->data->custom_type});
      }
      if (created || it->replace_data) {
        AppendProperties(batch, it->target->id, created ? nullptr : it->target.get(), *it->data);
      }
    }
    for (auto it = updates.rbegin(); it != updates.rend(); ++it) {
      if (!it->replace_children && live.contains(it->target.get())) {
        continue;
      }
      for (size_t i = 0; i < it->children.size(); ++i) {
        if (!retained_edges.contains(it->children[i].get())) {
          batch.emplace_back(InsertChild{it->target->id, it->children[i]->id, i});
        }
      }
    }
    if (root_changed) {
      batch.emplace_back(SetRoot{candidate ? candidate->id : std::string()});
    }
    pending_mutations_.insert(pending_mutations_.end(), std::make_move_iterator(batch.begin()),
                              std::make_move_iterator(batch.end()));
  }
  // Mark old ancestors before detaching, while that topology is still valid.
  for (const auto& update : updates) {
    if (update.replace_children && live.contains(update.target.get())) {
      update.target->MarkDirty(UpdateScope::kStructure);
    }
  }
  // Detach only changed relationships, before any insertion. Unchanged child
  // lists stay intact. Retain nodes until moves/reparenting have completed.
  for (auto& [id, node] : nodes_) {
    auto retained = next.find(id);
    if (retained == next.end() || retained->second != node) {
      handles_[node->handle] = nullptr;
      free_handles_.push_back(node->handle);
      node->handle = 0;
      node->parent = nullptr;
      node->children.clear();
    }
  }
  for (auto& update : updates) {
    if (update.replace_children) {
      update.target->children.clear();
    }
  }
  statistics_.removed += nodes_.size() - reused;
  for (auto& update : updates) {
    if (!live.contains(update.target.get())) {
      if (free_handles_.empty()) {
        update.target->handle = static_cast<NodeHandle>(handles_.size());
        handles_.push_back(update.target.get());
      } else {
        update.target->handle = free_handles_.back();
        free_handles_.pop_back();
        handles_[update.target->handle] = update.target.get();
      }
    }
    update.target->parent = update.parent;
    if (update.replace_children) {
      update.target->children = std::move(update.children);
    }
  }
  // All new parent pointers must be installed before propagation. Inverting
  // ancestry can otherwise temporarily form a cycle through old parent links.
  for (auto& update : updates) {
    if (update.replace_data) {
      update.target->UpdateResolvedData(std::move(*update.data));
    }
    if (update.replace_children || !live.contains(update.target.get())) {
      update.target->MarkDirty(UpdateScope::kStructure);
    }
  }
  root_ = candidate ? next.at(candidate->id) : nullptr;
  if (root_changed && root_) {
    root_->MarkDirty(UpdateScope::kStructure);
  }
  nodes_ = std::move(next);
  statistics_.created += created;
  statistics_.reused += reused;
  return Status::Ok();
}

}  // namespace templatex
