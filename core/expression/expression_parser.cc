#include <algorithm>

#include "core/expression/expression_internal.h"

namespace templatex::expression_internal {

namespace {

class Parser {
 public:
  Parser(std::string_view source, const ExpressionLimits& limits)
      : tokens_(Tokenize(source, limits)), limits_(limits) {}

  N Parse() {
    auto root = Expression(0);
    if (Peek().kind != TokenKind::End) {
      Syntax();
    }
    if (diagnostic_) {
      throw *diagnostic_;
    }
    return root;
  }

 private:
  const Token& Peek() const { return tokens_[pos_]; }

  [[noreturn]] void Syntax() const { Fail("SyntaxError", Peek().line, Peek().column); }

  bool Take(std::string_view s) {
    if (Peek().text != s) {
      return false;
    }
    ++pos_;
    return true;
  }

  void Expect(std::string_view s) {
    if (!Take(s)) {
      Syntax();
    }
  }

  N Make(Node::Kind kind, const Token& start, std::string_view name = {}) {
    if (++nodes_ > limits_.ast_nodes && !diagnostic_) {
      diagnostic_ = Failure{"BudgetError: AST nodes at 1:0"};
    }
    auto n = std::make_unique<Node>();
    n->kind = kind;
    n->line = start.line;
    n->column = start.column;
    n->name = name;
    return n;
  }

  // Finish checking syntax even if a literal or function is invalid.
  template <class Fn>
  void Semantic(Fn fn) {
    if (diagnostic_) {
      return;
    }
    try {
      fn();
    } catch (const Failure& f) {
      diagnostic_ = f;
    }
  }

  void Depth(size_t depth) {
    deepest_ = std::max(deepest_, depth);
    if (depth > limits_.depth) {
      Fail("BudgetError: AST depth");
    }
  }

  static int Precedence(std::string_view op) {
    if (op == "||") {
      return 1;
    }
    if (op == "&&") {
      return 2;
    }
    if (op == "==" || op == "!=") {
      return 3;
    }
    if (op == "<" || op == "<=" || op == ">" || op == ">=") {
      return 4;
    }
    if (op == "+" || op == "-") {
      return 5;
    }
    if (op == "*" || op == "/" || op == "%") {
      return 6;
    }
    return 0;
  }

  N BinaryTail(N left, const Token& start, int minimum, size_t depth) {
    while (int prec = Precedence(Peek().text)) {
      if (prec < minimum) {
        break;
      }
      auto n = Make(Node::Binary, start, tokens_[pos_++].text);
      n->children.push_back(std::move(left));
      auto rhs = Peek();
      auto right = Unary(depth + 1);
      n->children.push_back(BinaryTail(std::move(right), rhs, prec + 1, depth + 1));
      left = std::move(n);
    }
    return left;
  }

  N Coalesce(size_t depth, bool allow_logical) {
    auto start = Peek();
    auto left = BinaryTail(Unary(depth), start, 3, depth);
    if (!Take("??")) {
      return allow_logical ? BinaryTail(std::move(left), start, 1, depth) : std::move(left);
    }
    auto n = Make(Node::Binary, start, "??");
    n->children.push_back(std::move(left));
    n->children.push_back(Coalesce(depth + 1, false));
    return n;
  }

  N Expression(size_t depth) {
    auto start = Peek();
    const size_t enclosing_depth = deepest_;
    deepest_ = depth;
    auto left = Coalesce(depth, true);
    bool conditional = Take("?");
    // The condition is one level below a ternary, including transparent groups.
    if (conditional) {
      Depth(deepest_ + 1);
    }
    deepest_ = std::max(deepest_, enclosing_depth);
    if (!conditional) {
      return left;
    }
    auto n = Make(Node::Conditional, start);
    n->children.push_back(std::move(left));
    n->children.push_back(Expression(depth + 1));
    Expect(":");
    n->children.push_back(Expression(depth + 1));
    return n;
  }

  N Unary(size_t depth) {
    Depth(depth);
    auto start = Peek();
    if (Take("!") || Take("-") || Take("+")) {
      auto n = Make(Node::Unary, start, start.text);
      n->children.push_back(Unary(depth + 1));
      return n;
    }
    auto base = Primary(depth);
    bool chain = false;
    while (Peek().text == "." || Peek().text == "?." || Peek().text == "[") {
      auto n = Make(Node::Access, start);
      bool dot = Take(".");
      n->optional = !dot && Take("?.");
      chain |= n->optional;
      n->children.push_back(std::move(base));
      if (!dot && Take("[")) {
        n->children.push_back(Expression(depth + 1));
        Expect("]");
      } else {
        if (Peek().kind != TokenKind::Identifier) {
          Syntax();
        }
        auto key = Make(Node::Literal, start);
        key->literal = Value(std::string(tokens_[pos_++].text));
        n->children.push_back(std::move(key));
      }
      base = std::move(n);
    }
    if (!chain) {
      return base;
    }
    auto n = Make(Node::Chain, start);
    n->children.push_back(std::move(base));
    return n;
  }

  N Primary(size_t depth) {
    auto t = Peek();
    if (Take("(")) {
      auto n = Expression(depth + 1);
      Expect(")");
      return n;
    }
    if (t.kind == TokenKind::Identifier || t.text == "[" || t.text == "{") {
      ++pos_;
      if (t.kind == TokenKind::Identifier && !Take("(")) {
        return Make(Node::Identifier, t, t.text);
      }
      bool object = t.text == "{";
      bool call = t.kind == TokenKind::Identifier;
      auto n = Make(call ? Node::Call : object ? Node::Object : Node::Array, t, call ? t.text : "");
      auto end = call ? ")" : object ? "}" : "]";
      std::set<std::string, std::less<>> keys;
      if (!Take(end)) {
        do {
          if (object) {
            if (Peek().kind != TokenKind::String) {
              Syntax();
            }
            auto key_token = tokens_[pos_++];
            Semantic([&] {
              auto key = Decode(key_token.text);
              if (!keys.insert(key).second) {
                Fail("DuplicateKey: " + key, t.line, t.column);
              }
              n->keys.push_back(std::move(key));
            });
            Expect(":");
          }
          n->children.push_back(Expression(depth + 1));
        } while (Take(","));
        Expect(end);
      }
      if (call) {
        Semantic([&] {
          if (t.text != "len" && t.text != "concat" && t.text != "min" && t.text != "max" &&
              t.text != "abs") {
            Fail("UnknownFunction: " + n->name, t.line, t.column);
          }
          if ((t.text == "len" || t.text == "abs") ? n->children.size() != 1
                                                   : n->children.empty()) {
            Fail("ArityError: " + n->name, t.line, t.column);
          }
        });
      }
      return n;
    }
    if (t.kind != TokenKind::Number && t.kind != TokenKind::String &&
        t.kind != TokenKind::Keyword) {
      Syntax();
    }
    ++pos_;
    auto n = Make(Node::Literal, t);
    Semantic([&] {
      if (t.kind == TokenKind::Number) {
        n->literal = Value(NumberLiteral(t));
      } else if (t.kind == TokenKind::String) {
        n->literal = Value(Decode(t.text));
      } else if (t.text != "null") {
        n->literal = Value(t.text == "true");
      }
    });
    return n;
  }

  std::vector<Token> tokens_;
  const ExpressionLimits& limits_;
  size_t pos_ = 0;
  size_t nodes_ = 0;
  size_t deepest_ = 0;
  std::optional<Failure> diagnostic_;
};

}  // namespace

N Parse(std::string_view source, const ExpressionLimits& limits) {
  return Parser(source, limits).Parse();
}

}  // namespace templatex::expression_internal
