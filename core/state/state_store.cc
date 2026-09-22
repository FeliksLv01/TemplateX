#include "core/state/state_store.h"

#include <utility>

namespace templatex {

void StateStore::Replace(Value root) {
  root_ = std::move(root);
  ++revision_;
}

const Value* StateStore::ReadTopLevel(std::string_view key) const {
  const auto* object = std::get_if<Value::Object>(&root_.storage());
  if (object == nullptr) {
    return nullptr;
  }
  const auto iterator = object->find(key);
  return iterator == object->end() ? nullptr : &iterator->second;
}

}  // namespace templatex
