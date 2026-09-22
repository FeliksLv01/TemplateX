#ifndef TEMPLATEX_CORE_CATALOG_CATALOG_H_
#define TEMPLATEX_CORE_CATALOG_CATALOG_H_

#include <set>
#include <string>

namespace templatex {

class Catalog final {
 public:
  void RegisterComponent(std::string type);
  bool SupportsComponent(const std::string& type) const;

 private:
  std::set<std::string, std::less<>> component_types_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_CATALOG_CATALOG_H_
