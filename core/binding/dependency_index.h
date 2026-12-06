#ifndef TEMPLATEX_CORE_BINDING_DEPENDENCY_INDEX_H_
#define TEMPLATEX_CORE_BINDING_DEPENDENCY_INDEX_H_

#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace templatex {

class DependencyIndex final {
 public:
  // Consumer is the binding's index within its owning node-tree binding table.
  void Replace(size_t consumer, std::vector<std::string> paths);
  void Remove(size_t consumer);
  std::set<size_t> ConsumersFor(std::string_view path) const;

 private:
  std::map<size_t, std::vector<std::string>> paths_by_consumer_;
  std::map<std::string, std::set<size_t>, std::less<>> consumers_by_path_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_BINDING_DEPENDENCY_INDEX_H_
