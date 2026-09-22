#include "core/binding/dependency_index.h"

#include <utility>

namespace templatex {

void DependencyIndex::Replace(std::string consumer, std::set<std::string, std::less<>> paths) {
  paths_by_consumer_.insert_or_assign(std::move(consumer), std::move(paths));
}

std::set<std::string, std::less<>> DependencyIndex::ConsumersFor(std::string_view path) const {
  std::set<std::string, std::less<>> consumers;
  for (const auto& [consumer, paths] : paths_by_consumer_) {
    if (paths.contains(path)) {
      consumers.insert(consumer);
    }
  }
  return consumers;
}

}  // namespace templatex
