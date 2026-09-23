#ifndef TEMPLATEX_CORE_VALUE_VALUE_H_
#define TEMPLATEX_CORE_VALUE_VALUE_H_

#include <map>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace templatex {

class Value final {
 public:
  using Array = std::vector<Value>;
  using Object = std::map<std::string, Value, std::less<>>;
  using Storage = std::variant<std::monostate, bool, double, std::string, Array, Object>;

  Value() = default;
  explicit Value(bool value) : storage_(value) {}
  explicit Value(double value) : storage_(value) {}
  explicit Value(std::string value) : storage_(std::move(value)) {}
  explicit Value(Array value) : storage_(std::move(value)) {}
  explicit Value(Object value) : storage_(std::move(value)) {}

  bool is_null() const { return std::holds_alternative<std::monostate>(storage_); }
  const Storage& storage() const { return storage_; }
  bool operator==(const Value&) const = default;

 private:
  Storage storage_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_VALUE_VALUE_H_
