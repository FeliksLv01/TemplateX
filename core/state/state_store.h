#ifndef TEMPLATEX_CORE_STATE_STATE_STORE_H_
#define TEMPLATEX_CORE_STATE_STATE_STORE_H_

#include <functional>
#include <optional>
#include <string_view>
#include <unordered_map>

#include "core/base/revision.h"
#include "core/base/status.h"
#include "core/value/value.h"

namespace templatex {

class StateStore final {
 public:
  StateStore() = default;

  explicit StateStore(size_t node_limit) : node_limit_(node_limit) {}

  Revision revision() const { return revision_; }

  const Value& root() const { return root_; }

  // Prepare never publishes. The caller evaluates/validates bindings before
  // replacing the active state. Both operations preserve state on invalid input.
  [[nodiscard]] Status PreparePatch(const Value& patch, Value* candidate) const;
  [[nodiscard]] Status Replace(Value root);
  // The publisher sees the candidate on the engine thread. Failure restores the original row.
  Status EditRow(const std::string& field, const std::string& key, Value row, bool insert,
                 const std::optional<std::string>& before,
                 const std::function<Status(size_t, const Value&)>& publish);
  Status IndexRows(const std::string& field);

  void CommitReplacement(StateStore validated) {
    validated.revision_ = revision_ + 1;
    *this = std::move(validated);
  }

  const Value* ReadTopLevel(std::string_view key) const;

 private:
  std::unordered_map<std::string, std::unordered_map<std::string, size_t>> indices_;
  size_t node_limit_ = 10000;
  size_t nodes_ = 1;
  Revision revision_ = 0;
  Value root_{Value::Object{}};
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_STATE_STATE_STORE_H_
