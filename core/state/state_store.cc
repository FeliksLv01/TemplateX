#include "core/state/state_store.h"

#include <utility>
#include <cmath>

namespace templatex {
namespace {
Status Validate(const Value& value, size_t* count, size_t depth = 0) {
  if (++*count > 10000 || depth > 32) return Status::InvalidArgument("JSON budget exceeded");
  if (const auto* number = std::get_if<double>(&value.storage())) {
    if (!std::isfinite(*number) || (std::trunc(*number) == *number && std::abs(*number) > 9007199254740991.0))
      return Status::InvalidArgument("invalid or unsafe number");
  }
  if (const auto* array = std::get_if<Value::Array>(&value.storage())) {
    for (const auto& child : *array) {
      auto status = Validate(child, count, depth + 1);
      if (!status.ok()) return status;
    }
  }
  if (const auto* object = std::get_if<Value::Object>(&value.storage())) {
    for (const auto& [key, child] : *object) {
      auto status = Validate(child, count, depth + 1);
      if (!status.ok()) return status;
    }
  }
  return Status::Ok();
}
Status ValidateRoot(const Value& root) {
  if (!std::holds_alternative<Value::Object>(root.storage()))
    return Status::InvalidArgument("state must be object");
  size_t count = 0;
  return Validate(root, &count);
}
}  // namespace

Status StateStore::Replace(Value root) {
  auto status = ValidateRoot(root);
  if (!status.ok()) return status;
  root_ = std::move(root);
  ++revision_;
  return Status::Ok();
}

Status StateStore::PreparePatch(const Value& patch, Value* candidate) const {
  if (!candidate) return Status::InvalidArgument("candidate must not be null");
  auto status = ValidateRoot(patch);
  if (!status.ok()) return status;
  auto object = std::get<Value::Object>(root_.storage());
  for (const auto& [key, value] : std::get<Value::Object>(patch.storage()))
    object.insert_or_assign(key, value);
  Value next(std::move(object));
  status = ValidateRoot(next);
  if (!status.ok()) return status;
  *candidate = std::move(next);
  return Status::Ok();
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
