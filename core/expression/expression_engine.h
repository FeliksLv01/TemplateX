#ifndef TEMPLATEX_CORE_EXPRESSION_EXPRESSION_ENGINE_H_
#define TEMPLATEX_CORE_EXPRESSION_EXPRESSION_ENGINE_H_

#include <cstddef>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "core/base/status.h"
#include "core/value/value.h"

namespace templatex {

class ExpressionEngine {
 public:
  virtual ~ExpressionEngine() = default;
  static std::unique_ptr<ExpressionEngine> Create();
  virtual Status Evaluate(std::string_view source, const Value& context, Value* result) = 0;
};

// Immutable compiled expressions may be evaluated repeatedly with fresh JSON values.
// No parser/runtime implementation types cross this API.
struct ExpressionLimits {
  size_t source_bytes = 8192;
  size_t tokens = 512;
  size_t ast_nodes = 512;
  size_t depth = 64;
  size_t steps = 10000;
  size_t value_nodes = 10000;
  size_t string_bytes = 65536;
};
struct ExpressionResult {
  Value value;
  // Conservative JSON Pointer subscriptions, including ancestors of accesses.
  std::set<std::string> reads;
  size_t steps = 0;
};
class CompiledExpression final {
 public:
  struct Impl;
  static Status Compile(std::string_view source, std::shared_ptr<const CompiledExpression>* output,
                        ExpressionLimits limits = {});
  Status Evaluate(const Value& context, ExpressionResult* output) const;
  // Non-optional member chain with literal string keys; empty for computed expressions.
  const std::vector<std::string>& StaticMemberPath() const;
  ~CompiledExpression();

 private:
  explicit CompiledExpression(std::unique_ptr<Impl> impl);
  std::unique_ptr<Impl> impl_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_EXPRESSION_EXPRESSION_ENGINE_H_
