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

// Owned by one assembler. Counts from a successful scan can be charged again
// when another binding evaluates against the same immutable data snapshot.
class ExpressionInputCache final {
 private:
  friend struct ExpressionEvaluator;
  Value data_;
  size_t nodes_ = 0;
  size_t bytes_ = 0;
  size_t depth_limit_ = 0;
};

class CompiledExpression final {
 public:
  struct Impl;
  static Status Compile(std::string_view source, std::shared_ptr<const CompiledExpression>* output,
                        ExpressionLimits limits = {});
  static size_t ParseCountForCurrentThread();
  std::set<std::string> StaticDependencies() const;
  std::string Serialize() const;
  static Status Restore(std::string_view bytes, std::shared_ptr<const CompiledExpression>* output);
  Status Evaluate(const Value& context, ExpressionResult* output) const;
  Status Evaluate(const Value& context, ExpressionResult* output,
                  ExpressionInputCache& cache) const;
  // The assembler validates JSON once at ingestion. Charge only evaluated values.
  Status EvaluateValidated(const Value& context, ExpressionResult* output) const;
  // Append binding reads directly into assembler-owned storage.
  Status EvaluateValidated(const Value& context, ExpressionResult* output,
                           std::vector<std::string>& reads) const;
  // Non-optional member chain with literal string keys; empty for computed expressions.
  const std::vector<std::string>& StaticMemberPath() const;
  ~CompiledExpression();

 private:
  Status EvaluateImpl(const Value&, ExpressionResult*, ExpressionInputCache*,
                      bool validated = false, std::vector<std::string>* reads = nullptr) const;
  explicit CompiledExpression(std::unique_ptr<Impl> impl);
  std::unique_ptr<Impl> impl_;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_EXPRESSION_EXPRESSION_ENGINE_H_
