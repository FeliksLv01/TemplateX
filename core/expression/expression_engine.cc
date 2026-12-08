#include "core/base/binary_io.h"
#include "core/expression/expression_internal.h"

namespace templatex {

using namespace expression_internal;
namespace {
thread_local size_t parse_count = 0;
}  // namespace
CompiledExpression::CompiledExpression(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}

CompiledExpression::~CompiledExpression() = default;

const std::vector<std::string>& CompiledExpression::StaticMemberPath() const {
  return impl_->static_member_path;
}

size_t CompiledExpression::ParseCountForCurrentThread() { return parse_count; }

std::set<std::string> CompiledExpression::StaticDependencies() const {
  if (impl_->dependencies) {
    return *impl_->dependencies;
  }
  std::set<std::string> paths;
  Dependencies(*impl_->root, paths);
  return paths;
}

std::string CompiledExpression::Serialize() const {
  wire::Writer w;
  WriteNode(w, *impl_->root);
  auto paths = StaticDependencies();
  w.Var(paths.size());
  for (auto& path : paths) {
    w.Text(path);
  }
  return std::move(w.bytes);
}

Status CompiledExpression::Restore(std::string_view bytes,
                                   std::shared_ptr<const CompiledExpression>* output) {
  try {
    wire::Require(output && bytes.size() <= 65536, "invalid binary expression");
    wire::Reader r{bytes};
    auto impl = std::make_unique<Impl>();
    auto remaining = impl->limits.ast_nodes;
    impl->root = ReadNode(r, remaining, 0);
    CheckTypes(*impl->root);
    impl->static_member_path = MemberPath(*impl->root);
    auto& paths = impl->dependencies.emplace();
    Dependencies(*impl->root, paths);
    wire::Require(r.Var() == paths.size(), "invalid expression dependency count");
    for (auto& path : paths) {
      wire::Require(r.Text() == path, "invalid expression dependency");
    }
    r.End();
    *output = std::shared_ptr<const CompiledExpression>(new CompiledExpression(std::move(impl)));
    return Status::Ok();
  } catch (const Failure& f) {
    return Status::InvalidArgument(f.message);
  } catch (const std::exception& e) {
    return Status::InvalidArgument(e.what());
  }
}

Status CompiledExpression::Compile(std::string_view source,
                                   std::shared_ptr<const CompiledExpression>* output,
                                   ExpressionLimits limits) {
  if (!output) {
    return Status::InvalidArgument("null output");
  }
  try {
    // Hard ceilings protect parser recursion before an AST exists; callers may tighten them.
    if (limits.source_bytes > 8192 || limits.tokens > 512 || limits.depth > 64 ||
        limits.ast_nodes > 512) {
      Fail("BudgetError: compile limits exceed hard ceiling");
    }
    if (source.size() > limits.source_bytes) {
      Fail("BudgetError: source bytes");
    }
    Scalars(source);
    ++parse_count;
    auto root = Parse(source, limits);
    CheckDepth(*root, limits.depth);
    CheckTypes(*root);
    auto impl = std::make_unique<Impl>();
    // Reuse the validated AST instead of reparsing source text in instance consumers.
    impl->static_member_path = MemberPath(*root);
    impl->root = std::move(root);
    impl->limits = limits;
    *output = std::shared_ptr<const CompiledExpression>(new CompiledExpression(std::move(impl)));
    return Status::Ok();
  } catch (const Failure& f) {
    return Status::InvalidArgument(f.message);
  } catch (const std::exception&) {
    return Status::Internal("expression compile failure");
  } catch (...) {
    return Status::Internal("unknown expression compile failure");
  }
}

namespace {
class DefaultEngine final : public ExpressionEngine {
 public:
  Status Evaluate(std::string_view source, const Value& context, Value* result) override {
    if (!result) {
      return Status::InvalidArgument("null output");
    }
    std::shared_ptr<const CompiledExpression> compiled;
    auto status = CompiledExpression::Compile(source, &compiled);
    if (!status.ok()) {
      return status;
    }
    ExpressionResult output;
    status = compiled->Evaluate(context, &output);
    if (status.ok()) {
      *result = std::move(output.value);
    }
    return status;
  }
};
}  // namespace

std::unique_ptr<ExpressionEngine> ExpressionEngine::Create() {
  return std::make_unique<DefaultEngine>();
}

}  // namespace templatex
