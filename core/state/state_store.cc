#include "core/state/state_store.h"

#include <utility>

#include "core/base/parse_utils.h"

namespace templatex {
namespace {
Status Validate(const Value& value, size_t* count, size_t limit, size_t depth = 0) {
  if (++*count > limit || depth > 32) {
    return Status::InvalidArgument("JSON budget exceeded");
  }
  if (const auto* number = value.As<double>()) {
    if (!IsSafeNumber(*number)) {
      return Status::InvalidArgument("invalid or unsafe number");
    }
  }
  if (const auto* array = value.As<Value::Array>()) {
    for (const auto& child : *array) {
      auto status = Validate(child, count, limit, depth + 1);
      if (!status.ok()) {
        return status;
      }
    }
  }
  if (const auto* object = value.As<Value::Object>()) {
    for (const auto& [key, child] : *object) {
      auto status = Validate(child, count, limit, depth + 1);
      if (!status.ok()) {
        return status;
      }
    }
  }
  return Status::Ok();
}

Status ValidateRoot(const Value& root, size_t& count, size_t limit) {
  if (!root.Is<Value::Object>()) {
    return Status::InvalidArgument("state must be object");
  }
  return Validate(root, &count, limit);
}
}  // namespace

Status StateStore::Replace(Value root) {
  size_t count = 0;
  auto status = ValidateRoot(root, count, node_limit_);
  if (!status.ok()) {
    return status;
  }
  std::erase_if(indices_, [&](const auto& index) {
    const auto& next = *root.As<Value::Object>();
    auto it = next.find(index.first);
    return it == next.end() || &ReadTopLevel(index.first)->storage() != &it->second.storage();
  });
  nodes_ = count;
  root_ = std::move(root);
  ++revision_;
  return Status::Ok();
}

Status StateStore::PreparePatch(const Value& patch, Value* candidate) const {
  if (!candidate) {
    return Status::InvalidArgument("candidate must not be null");
  }
  size_t count = 0;
  auto status = ValidateRoot(patch, count, node_limit_);
  if (!status.ok()) {
    return status;
  }
  auto object = *root_.As<Value::Object>();
  for (const auto& [key, value] : *patch.As<Value::Object>()) {
    object.insert_or_assign(key, value);
  }
  Value next(std::move(object));
  count = 0;
  status = ValidateRoot(next, count, node_limit_);
  if (!status.ok()) {
    return status;
  }
  *candidate = std::move(next);
  return Status::Ok();
}

Status StateStore::IndexRows(const std::string& field) {
  if (indices_.contains(field)) {
    return Status::Ok();
  }
  auto* value = ReadTopLevel(field);
  auto* rows = value ? value->As<Value::Array>() : nullptr;
  if (!rows) {
    return Status::InvalidArgument("list edit field must contain an array");
  }
  std::unordered_map<std::string, size_t> index;
  index.reserve(rows->size());
  for (size_t i = 0; i < rows->size(); ++i) {
    const auto* row = (*rows)[i].As<Value::Object>();
    if (!row || !row->contains("key")) {
      return Status::InvalidArgument("list edit requires keyed rows");
    }
    const auto* key = row->at("key").As<std::string>();
    if (!key || key->empty() || !index.emplace(*key, i).second) {
      return Status::InvalidArgument("list edit requires unique row keys");
    }
  }
  indices_.emplace(field, std::move(index));
  return Status::Ok();
}

Status StateStore::EditRow(const std::string& field, const std::string& key, Value row, bool insert,
                           const std::optional<std::string>& before,
                           const std::function<Status(size_t, const Value&)>& publish) {
  auto status = IndexRows(field);
  if (!status.ok()) {
    return status;
  }
  auto& index = indices_.at(field);
  if (insert && index.contains(key)) {
    return Status::InvalidArgument("duplicate inserted key");
  }
  size_t position = index.size();
  if (!insert || before) {
    auto it = index.find(before ? *before : key);
    if (it == index.end()) {
      return Status::InvalidArgument("list edit target key not found");
    }
    position = it->second;
  }
  const auto* object = row.As<Value::Object>();
  if (!object || !object->contains("key") || object->at("key") != Value(key)) {
    return Status::InvalidArgument("list edit requires matching row key");
  }
  size_t added = 0;
  size_t removed = 0;
  status = Validate(row, &added, node_limit_, 2);
  if (!status.ok()) {
    return status;
  }
  auto& rows = root_.MutableContainer<Value::Object>().at(field).MutableContainer<Value::Array>();
  Value old;
  if (!insert) {
    old = rows[position];
    status = Validate(old, &removed, node_limit_, 2);
    if (!status.ok()) {
      return status;
    }
  }
  if (nodes_ - removed + added > node_limit_) {
    return Status::InvalidArgument("JSON budget exceeded");
  }
  if (insert) {
    rows.insert(rows.begin() + position, std::move(row));
  } else {
    rows[position] = std::move(row);
  }
  if (insert) {
    index.emplace(key, position);
  }
  status = publish(position, old);
  if (!status.ok()) {
    if (insert) {
      rows.erase(rows.begin() + position);
      index.erase(key);
    } else {
      rows[position] = std::move(old);
    }
    return status;
  }
  if (insert) {
    for (size_t i = position + 1; i < rows.size(); ++i) {
      index.at(*rows[i].As<Value::Object>()->at("key").As<std::string>()) = i;
    }
  }
  nodes_ = nodes_ - removed + added;
  ++revision_;
  return Status::Ok();
}

const Value* StateStore::ReadTopLevel(std::string_view key) const {
  const auto* object = root_.As<Value::Object>();
  if (object == nullptr) {
    return nullptr;
  }
  const auto iterator = object->find(key);
  return iterator == object->end() ? nullptr : &iterator->second;
}

}  // namespace templatex
