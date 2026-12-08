#ifndef TEMPLATEX_CORE_EXPRESSION_EXPRESSION_INTERNAL_H_
#define TEMPLATEX_CORE_EXPRESSION_EXPRESSION_INTERNAL_H_

#include <optional>

#include "core/expression/expression_engine.h"

namespace templatex::wire {
struct Reader;
struct Writer;
}  // namespace templatex::wire

namespace templatex::expression_internal {

struct Failure {
  std::string message;
};

[[noreturn]] void Fail(std::string message, size_t line = 1, size_t column = 0);
size_t Scalars(std::string_view text);
std::string Decode(std::string_view text);
void NumberPolicy(double number);
std::string Pointer(std::string_view key);

struct Node {
  enum Kind {
    Literal,
    Identifier,
    Access,
    Chain,
    Call,
    Array,
    Object,
    Unary,
    Binary,
    Conditional
  } kind;

  bool optional = false;
  std::string name;
  Value literal;
  std::vector<std::unique_ptr<Node>> children;
  std::vector<std::string> keys;
  size_t line = 1;
  size_t column = 0;
};

using N = std::unique_ptr<Node>;
enum class TokenKind { Symbol, Identifier, Number, String, Keyword, End };

struct Token {
  TokenKind kind;
  std::string_view text;
  size_t line;
  size_t column;
};

std::vector<Token> Tokenize(std::string_view source, const ExpressionLimits& limits);
double NumberLiteral(const Token& token);
N Parse(std::string_view source, const ExpressionLimits& limits);
void CheckDepth(const Node& node, size_t max, size_t depth = 0);
void CheckTypes(const Node& node);
std::vector<std::string> MemberPath(const Node& root);
void Dependencies(const Node& node, std::set<std::string>& paths);
void WriteNode(wire::Writer& writer, const Node& node);
N ReadNode(wire::Reader& reader, size_t& remaining, size_t depth);

}  // namespace templatex::expression_internal

namespace templatex {

struct CompiledExpression::Impl {
  expression_internal::N root;
  std::vector<std::string> static_member_path;
  std::optional<std::set<std::string>> dependencies;
  ExpressionLimits limits;
};

}  // namespace templatex

#endif  // TEMPLATEX_CORE_EXPRESSION_EXPRESSION_INTERNAL_H_
