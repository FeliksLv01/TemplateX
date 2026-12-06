#include "core/binding/dependency_index.h"

#include <utility>

namespace templatex {

void DependencyIndex::Replace(size_t consumer, std::vector<std::string> paths) {
  Remove(consumer);
  if (paths.empty()) {
    return;
  }
  for (const auto& path : paths) {
    consumers_by_path_[path].insert(consumer);
  }
  paths_by_consumer_.emplace(consumer, std::move(paths));
}

void DependencyIndex::Remove(size_t consumer) {
  auto found = paths_by_consumer_.find(consumer);
  if (found == paths_by_consumer_.end()) {
    return;
  }
  for (const auto& path : found->second) {
    auto reverse = consumers_by_path_.find(path);
    if (reverse == consumers_by_path_.end()) {
      continue;
    }
    reverse->second.erase(consumer);
    if (reverse->second.empty()) {
      consumers_by_path_.erase(reverse);
    }
  }
  paths_by_consumer_.erase(found);
}

std::set<size_t> DependencyIndex::ConsumersFor(std::string_view path) const {
  std::set<size_t> consumers;
  auto collect = [&](std::string_view key) {
    auto found = consumers_by_path_.find(key);
    if (found != consumers_by_path_.end()) {
      consumers.insert(found->second.begin(), found->second.end());
    }
  };
  // Exact and ancestor subscriptions. JSON Pointer boundaries avoid matching
  // /data/a against /data/ab; escaped slashes remain within their segment.
  collect(path);
  for (auto slash = path.rfind('/'); slash != std::string_view::npos;
       slash = slash == 0 ? std::string_view::npos : path.rfind('/', slash - 1)) {
    collect(path.substr(0, slash));
  }
  const std::string prefix = std::string(path) + '/';
  for (auto it = consumers_by_path_.lower_bound(prefix);
       it != consumers_by_path_.end() && it->first.starts_with(prefix); ++it) {
    consumers.insert(it->second.begin(), it->second.end());
  }
  return consumers;
}

}  // namespace templatex
