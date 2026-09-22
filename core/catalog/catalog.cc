#include "core/catalog/catalog.h"

#include <utility>

namespace templatex {

void Catalog::RegisterComponent(std::string type) { component_types_.insert(std::move(type)); }

bool Catalog::SupportsComponent(const std::string& type) const {
  return component_types_.contains(type);
}

}  // namespace templatex
