#include "core/renderer/dom/element.h"

namespace templatex {

std::shared_ptr<Element> Element::Clone() const {
  auto result = std::make_shared<Element>();
  static_cast<ElementData&>(*result) = *this;
  result->id = id;
  result->children.reserve(children.size());
  for (const auto& child : children) {
    auto copy = child->Clone();
    copy->parent = result.get();
    result->children.push_back(std::move(copy));
  }
  return result;
}

}  // namespace templatex
