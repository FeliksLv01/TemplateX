#ifndef TEMPLATEX_CORE_VALUE_VALUE_H_
#define TEMPLATEX_CORE_VALUE_VALUE_H_

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "core/base/overloaded.h"

namespace templatex {

// Ingestion bounds for business data, independent of per-expression work.
inline constexpr size_t kMaxDataNodes = 250000;
inline constexpr size_t kMaxJsonBytes = 1024 * 1024;

class Value final {
 public:
  using Array = std::vector<Value>;
  using Object = std::map<std::string, Value, std::less<>>;
  using Storage = std::variant<std::monostate, bool, double, std::string, Array, Object>;

  Value() : storage_(Storage{}) {}

  explicit Value(bool value) : storage_(Storage(value)) {}

  explicit Value(double value) : storage_(Storage(value)) {}

  explicit Value(std::string value) : storage_(std::make_shared<Storage>(std::move(value))) {}

  explicit Value(Array value) : storage_(std::make_shared<Storage>(std::move(value))) {}

  explicit Value(Object value) : storage_(std::make_shared<Storage>(std::move(value))) {}

  template <class T>
  [[nodiscard]] bool Is() const {
    return std::holds_alternative<T>(storage());
  }

  template <class T>
  [[nodiscard]] const T* As() const {
    return std::get_if<T>(&storage());
  }

  [[nodiscard]] std::optional<bool> AsBool() const {
    if (auto p = As<bool>()) {
      return *p;
    }
    return std::nullopt;
  }

  [[nodiscard]] std::optional<double> AsNumber() const {
    if (auto p = As<double>()) {
      return *p;
    }
    return std::nullopt;
  }

  [[nodiscard]] std::optional<std::string_view> AsString() const {
    if (auto p = As<std::string>()) {
      return *p;
    }
    return std::nullopt;
  }

  template <class... Fs>
  decltype(auto) Visit(Fs&&... fs) const {
    return std::visit(Overloaded{std::forward<Fs>(fs)...}, storage());
  }

  bool is_null() const { return std::holds_alternative<std::monostate>(storage()); }

  const Storage& storage() const {
    if (const auto* shared = std::get_if<std::shared_ptr<Storage>>(&storage_)) {
      return *shared ? **shared : NullStorage();
    }
    return std::get<Storage>(storage_);
  }

  bool operator==(const Value& other) const {
    if (storage().index() != other.storage().index()) {
      return false;
    }
    const auto* shared = std::get_if<std::shared_ptr<Storage>>(&storage_);
    const auto* other_shared = std::get_if<std::shared_ptr<Storage>>(&other.storage_);
    return (shared && other_shared && *shared == *other_shared) || storage() == other.storage();
  }

  static Value ShallowCopy(const Value& source) {
    if (const auto* array = source.As<Array>()) {
      return Value(*array);
    }
    if (const auto* object = source.As<Object>()) {
      return Value(*object);
    }
    return source;
  }

  static Value Clone(const Value& source) {
    if (const auto* text = source.As<std::string>()) {
      return Value(std::string(*text));
    }
    if (const auto* array = source.As<Array>()) {
      Array copy;
      copy.reserve(array->size());
      for (const auto& item : *array) {
        copy.push_back(Clone(item));
      }
      return Value(std::move(copy));
    }
    if (const auto* object = source.As<Object>()) {
      Object copy;
      for (const auto& [key, item] : *object) {
        copy.emplace(key, Clone(item));
      }
      return Value(std::move(copy));
    }
    return source;
  }

 private:
  friend class StateStore;
  friend class ListItems;

  template <class T>
  T& MutableContainer() {
    auto& shared = std::get<std::shared_ptr<Storage>>(storage_);
    if (shared.use_count() != 1) {
      shared = std::make_shared<Storage>(*shared);
    }
    return std::get<T>(*shared);
  }

  static const Storage& NullStorage() {
    static const Storage null;
    return null;
  }

  // Null, booleans, and numbers stay inline. Strings, objects, and arrays
  // retain immutable shared storage.
  std::variant<Storage, std::shared_ptr<Storage>> storage_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_VALUE_VALUE_H_
