#ifndef TEMPLATEX_CORE_BINDING_DEPENDENCY_INDEX_H_
#define TEMPLATEX_CORE_BINDING_DEPENDENCY_INDEX_H_

#include <map>
#include <set>
#include <string>
#include <string_view>

namespace templatex {

class DependencyIndex final {
 public:
  void Replace(std::string consumer, std::set<std::string, std::less<>> paths);
  std::set<std::string, std::less<>> ConsumersFor(std::string_view path) const;

 private:
  std::map<std::string, std::set<std::string, std::less<>>, std::less<>> paths_by_consumer_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_BINDING_DEPENDENCY_INDEX_H_
