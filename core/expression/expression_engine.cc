#include "core/expression/expression_engine.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "core/base/binary_io.h"

namespace templatex {
namespace {
thread_local size_t parse_count = 0;

struct Failure {
  std::string message;
};

[[noreturn]] void Fail(std::string message, size_t line = 1, size_t column = 0) {
  throw Failure{std::move(message) + " at " + std::to_string(line) + ":" + std::to_string(column)};
}

// Reject overlong UTF-8, surrogate scalars and out-of-range code points.
size_t Scalars(std::string_view text) {
  size_t count = 0;
  for (size_t i = 0; i < text.size(); ++count) {
    unsigned char c = text[i++];
    if (c < 128) {
      continue;
    }
    size_t n = c >= 0xc2 && c <= 0xdf   ? 1
               : c >= 0xe0 && c <= 0xef ? 2
               : c >= 0xf0 && c <= 0xf4 ? 3
                                        : 0;
    if (!n || i + n > text.size()) {
      Fail("UnicodeError: invalid UTF-8");
    }
    unsigned cp = c & ((1u << (6 - n)) - 1);
    for (size_t j = 0; j < n; ++j) {
      unsigned char next = text[i++];
      if ((next & 0xc0) != 0x80) {
        Fail("UnicodeError: invalid continuation");
      }
      cp = (cp << 6) | (next & 63);
    }
    if (cp < (n == 1   ? 128u
              : n == 2 ? 2048u
                       : 65536u) ||
        cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) {
      Fail("UnicodeError: invalid scalar");
    }
  }
  return count;
}

void AppendScalar(std::string& out, unsigned cp) {
  if (cp < 128) {
    out += static_cast<char>(cp);
  } else if (cp < 2048) {
    out += static_cast<char>(0xc0 | cp >> 6);
    out += static_cast<char>(0x80 | (cp & 63));
  } else if (cp < 65536) {
    out += static_cast<char>(0xe0 | cp >> 12);
    out += static_cast<char>(0x80 | ((cp >> 6) & 63));
    out += static_cast<char>(0x80 | (cp & 63));
  } else {
    out += static_cast<char>(0xf0 | cp >> 18);
    out += static_cast<char>(0x80 | ((cp >> 12) & 63));
    out += static_cast<char>(0x80 | ((cp >> 6) & 63));
    out += static_cast<char>(0x80 | (cp & 63));
  }
}

std::string Decode(std::string_view s) {
  std::string out;
  auto hex = [&](size_t pos) {
    unsigned cp = 0;
    if (pos + 4 > s.size() - 1) {
      Fail("UnicodeError: incomplete escape");
    }
    for (size_t j = pos; j < pos + 4; ++j) {
      char c = s[j];
      unsigned v = c >= '0' && c <= '9'   ? c - '0'
                   : c >= 'a' && c <= 'f' ? c - 'a' + 10
                   : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                          : 16;
      if (v == 16) {
        Fail("UnicodeError: invalid escape");
      }
      cp = cp * 16 + v;
    }
    return cp;
  };
  for (size_t i = 1; i + 1 < s.size(); ++i) {
    char c = s[i];
    if (c != '\\') {
      out += c;
      continue;
    }
    c = s[++i];
    switch (c) {
      case 'n':
        out += '\n';
        break;
      case 'r':
        out += '\r';
        break;
      case 't':
        out += '\t';
        break;
      case 'b':
        out += '\b';
        break;
      case 'f':
        out += '\f';
        break;
      case 'u': {
        unsigned cp = hex(i + 1);
        i += 4;
        if (cp >= 0xd800 && cp <= 0xdbff) {
          if (i + 6 >= s.size() || s[i + 1] != '\\' || s[i + 2] != 'u') {
            Fail("UnicodeError: unpaired surrogate");
          }
          unsigned low = hex(i + 3);
          if (low < 0xdc00 || low > 0xdfff) {
            Fail("UnicodeError: unpaired surrogate");
          }
          cp = 0x10000 + ((cp - 0xd800) << 10) + low - 0xdc00;
          i += 6;
        } else if (cp >= 0xdc00 && cp <= 0xdfff) {
          Fail("UnicodeError: unpaired surrogate");
        }
        AppendScalar(out, cp);
        break;
      }
      default:
        out += c;
    }
  }
  Scalars(out);
  return out;
}

void NumberPolicy(double n) {
  if (!std::isfinite(n)) {
    Fail("ArithmeticError: non-finite number");
  }
  if (std::trunc(n) == n && std::abs(n) > 9007199254740991.0) {
    Fail("ArithmeticError: unsafe integer");
  }
}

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

bool Digit(char c) { return c >= '0' && c <= '9'; }

bool Letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }

bool HexDigit(char c) { return Digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }

std::vector<Token> Tokenize(std::string_view source, const ExpressionLimits& limits) {
  if (source.starts_with("\xef\xbb\xbf")) {
    source.remove_prefix(3);
  }
  std::vector<Token> tokens;
  size_t line = 1;
  size_t column = 0;
  size_t pos = 0;
  auto at = [&](size_t index) { return index < source.size() ? source[index] : '\0'; };
  while (pos < source.size()) {
    size_t start = pos;
    char c = source[pos++];
    if (c == '\n') {
      ++line;
      column = 0;
      continue;
    }
    if (c == ' ' || c == '\t' || c == '\r') {
      ++column;
      continue;
    }
    TokenKind kind = TokenKind::Symbol;
    if (Letter(c)) {
      while (Letter(at(pos)) || Digit(at(pos))) {
        ++pos;
      }
      auto id = source.substr(start, pos - start);
      kind = id == "true" || id == "false" || id == "null" ? TokenKind::Keyword
                                                           : TokenKind::Identifier;
    } else if (Digit(c)) {
      kind = TokenKind::Number;
      if (c != '0') {
        while (Digit(at(pos))) {
          ++pos;
        }
      }
      if (at(pos) == '.' && Digit(at(pos + 1))) {
        ++pos;
        while (Digit(at(pos))) {
          ++pos;
        }
      }
      if (at(pos) == 'e' || at(pos) == 'E') {
        size_t exp = pos + 1;
        if (at(exp) == '-' || at(exp) == '+') {
          ++exp;
        }
        if (Digit(at(exp))) {
          pos = exp + 1;
          while (Digit(at(pos))) {
            ++pos;
          }
        }
      }
    } else if (c == '"' || c == '\'') {
      kind = TokenKind::String;
      while (at(pos) != c) {
        if (static_cast<unsigned char>(at(pos)) < 32) {
          Fail("SyntaxError", line, column);
        }
        if (source[pos++] != '\\') {
          continue;
        }
        char escape = at(pos++);
        if (escape == 'u') {
          for (int i = 0; i < 4; ++i) {
            if (!HexDigit(at(pos++))) {
              Fail("SyntaxError", line, column);
            }
          }
        } else if (std::string_view("\"'\\/bfnrt").find(escape) == std::string_view::npos) {
          Fail("SyntaxError", line, column);
        }
      }
      ++pos;
    } else {
      auto pair = source.substr(start, 2);
      if (pair == "??" || pair == "?." || pair == "||" || pair == "&&" || pair == "==" ||
          pair == "!=" || pair == "<=" || pair == ">=") {
        ++pos;
      } else if (std::string_view("?:<>+-*/%!.[()]{},").find(c) == std::string_view::npos) {
        Fail("SyntaxError", line, column);
      }
    }
    auto text = source.substr(start, pos - start);
    tokens.push_back({kind, text, line, column});
    column += kind == TokenKind::String ? Scalars(text) : text.size();
  }
  tokens.push_back({TokenKind::End, {}, line, column});
  if (tokens.size() > limits.tokens) {
    Fail("BudgetError: tokens");
  }
  size_t nesting = 0;
  for (const auto& token : tokens) {
    auto s = token.text;
    if ((s == "(" || s == "[" || s == "{") && ++nesting > limits.depth) {
      Fail("BudgetError: parser nesting");
    }
    if ((s == ")" || s == "]" || s == "}") && nesting) {
      --nesting;
    }
  }
  return tokens;
}

double NumberLiteral(const Token& token) {
  const auto text = token.text;
  if (text.size() <= 15 && std::all_of(text.begin(), text.end(), Digit)) {
    uint64_t integer = 0;
    for (char digit : text) {
      integer = 10 * integer + (digit - '0');
    }
    return static_cast<double>(integer);
  }
  // The numeric contract limits a positive exponent even on a zero mantissa.
  const size_t exponent = text.find_first_of("eE");
  if (exponent != text.npos && text[exponent + 1] != '-' &&
      text.substr(0, exponent).find_first_not_of("0.") == text.npos) {
    size_t decimal = text.find('.');
    size_t limit = 308 + (decimal == text.npos ? 0 : exponent - decimal - 1);
    size_t value = 0;
    for (char c : text.substr(exponent + 1)) {
      if (c == '+') {
        continue;
      }
      value = value * 10 + (c - '0');
      if (value > limit) {
        Fail("ArithmeticError: invalid number", token.line, token.column);
      }
    }
    return 0;
  }
  std::istringstream stream{std::string(text)};
  stream.imbue(std::locale::classic());
  double value = 0;
  stream >> value;
  // Some standard libraries set failbit for a correctly rounded subnormal or zero.
  if (stream.fail() && value > std::numeric_limits<double>::min()) {
    Fail("ArithmeticError: invalid number", token.line, token.column);
  }
  NumberPolicy(value);
  return value;
}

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
      std::set<std::string> keys;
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

std::string Pointer(std::string_view key) {
  std::string s;
  for (char c : key) {
    s += c == '~' ? "~0" : c == '/' ? "~1" : std::string(1, c);
  }
  return s;
}

struct ReadValue {
  Value value;
  bool missing = false;
  std::optional<std::string> path;
  bool short_circuited = false;
};
}  // namespace

struct ExpressionEvaluator {
  const ExpressionLimits& limits;
  const Value& context;
  ExpressionResult& result;
  std::vector<std::string>* binding_reads = nullptr;

  void RecordRead(const std::string& path) {
    if (binding_reads) {
      binding_reads->push_back(path);
    } else {
      result.reads.insert(path);
    }
  }

  size_t value_nodes = 0;
  size_t bytes = 0;

  void ScanData(const Value& data, ExpressionInputCache& cache) {
    // This subtree is always at depth one. Fall back to the original traversal
    // if replay could exceed a limit, preserving the first error and location.
    if (cache.nodes_ && &data.storage() == &cache.data_.storage() &&
        limits.depth >= cache.depth_limit_ && cache.nodes_ <= limits.value_nodes - value_nodes &&
        cache.bytes_ <= limits.string_bytes - bytes) {
      value_nodes += cache.nodes_;
      bytes += cache.bytes_;
      return;
    }
    const size_t previous_nodes = value_nodes;
    const size_t previous_bytes = bytes;
    Scan(data, 1);
    cache.data_ = data;
    cache.nodes_ = value_nodes - previous_nodes;
    cache.bytes_ = bytes - previous_bytes;
    cache.depth_limit_ = limits.depth;
  }

  void Scan(const Value& v, size_t depth = 0, ExpressionInputCache* input_cache = nullptr) {
    if (++value_nodes > limits.value_nodes || depth > limits.depth) {
      Fail("BudgetError: value nodes/depth");
    }
    if (auto p = std::get_if<double>(&v.storage())) {
      NumberPolicy(*p);
    }
    if (auto p = std::get_if<std::string>(&v.storage())) {
      bytes += p->size();
      if (bytes > limits.string_bytes) {
        Fail("BudgetError: string bytes");
      }
      Scalars(*p);
    }
    if (auto p = std::get_if<Value::Array>(&v.storage())) {
      for (auto& item : *p) {
        Scan(item, depth + 1);
      }
    }
    if (auto p = std::get_if<Value::Object>(&v.storage())) {
      for (auto& [key, item] : *p) {
        bytes += key.size();
        if (bytes > limits.string_bytes) {
          Fail("BudgetError: string bytes");
        }
        Scalars(key);
        if (input_cache && key == "data" && std::holds_alternative<Value::Object>(item.storage())) {
          ScanData(item, *input_cache);
        } else {
          Scan(item, depth + 1);
        }
      }
    }
  }

  void Present(const ReadValue& v) {
    if (v.missing) {
      Fail("MissingError: missing value");
    }
  }

  double Number(const ReadValue& v) {
    Present(v);
    auto p = std::get_if<double>(&v.value.storage());
    if (!p) {
      Fail("TypeError: expected number");
    }
    return *p;
  }

  bool Boolean(const ReadValue& v) {
    Present(v);
    auto p = std::get_if<bool>(&v.value.storage());
    if (!p) {
      Fail("TypeError: expected bool");
    }
    return *p;
  }

  bool Equal(const Value& a, const Value& b) {
    if (++result.steps > limits.steps) {
      Fail("BudgetError: comparison steps");
    }
    if (a.storage().index() != b.storage().index()) {
      return false;
    }
    if (a.is_null()) {
      return true;
    }
    if (auto p = std::get_if<bool>(&a.storage())) {
      return *p == std::get<bool>(b.storage());
    }
    if (auto p = std::get_if<double>(&a.storage())) {
      return *p == std::get<double>(b.storage());
    }
    if (auto p = std::get_if<std::string>(&a.storage())) {
      return *p == std::get<std::string>(b.storage());
    }
    if (auto p = std::get_if<Value::Array>(&a.storage())) {
      auto& q = std::get<Value::Array>(b.storage());
      if (p->size() != q.size()) {
        return false;
      }
      for (size_t i = 0; i < p->size(); ++i) {
        if (!Equal((*p)[i], q[i])) {
          return false;
        }
      }
    } else {
      auto& object = std::get<Value::Object>(a.storage());
      auto& q = std::get<Value::Object>(b.storage());
      if (object.size() != q.size()) {
        return false;
      }
      auto i = object.begin();
      auto j = q.begin();
      for (; i != object.end(); ++i, ++j) {
        if (i->first != j->first || !Equal(i->second, j->second)) {
          return false;
        }
      }
    }
    return true;
  }

  ReadValue Run(const Node& n, size_t depth = 0, bool receiver = false) {
    if (++result.steps > limits.steps || depth > limits.depth) {
      Fail("BudgetError: evaluation steps/depth", n.line, n.column);
    }
    try {
      auto v = Eval(n, depth, receiver);
      if (receiver && v.path &&
          (std::holds_alternative<Value::Object>(v.value.storage()) ||
           std::holds_alternative<Value::Array>(v.value.storage()))) {
        if (++value_nodes > limits.value_nodes) {
          Fail("BudgetError: value nodes/depth");
        }
      } else {
        Scan(v.value);
      }
      return v;
    } catch (const Failure& f) {
      // Preserve the innermost AST location; helpers use an unlocated default.
      auto message = f.message;
      if (message.ends_with(" at 1:0")) {
        message = message.substr(0, message.size() - 7) + " at " + std::to_string(n.line) + ":" +
                  std::to_string(n.column);
      }
      throw Failure{std::move(message)};
    }
  }

  ReadValue Eval(const Node& n, size_t depth, bool receiver) {
    auto child = [&](size_t i) { return Run(*n.children[i], depth + 1); };
    auto value = [](Value v) { return ReadValue{std::move(v), false, std::nullopt}; };
    if (n.kind == Node::Literal) {
      return value(n.literal);
    }
    if (n.kind == Node::Identifier) {
      auto& obj = std::get<Value::Object>(context.storage());
      auto i = obj.find(n.name);
      auto path = "/" + Pointer(n.name);
      RecordRead(path);
      return {i == obj.end() ? Value() : i->second, i == obj.end(), path};
    }
    if (n.kind == Node::Chain) {
      auto base = Run(*n.children[0], depth + 1, receiver);
      base.short_circuited = false;
      return base;
    }
    if (n.kind == Node::Access) {
      auto base = Run(*n.children[0], depth + 1, true);
      if (base.short_circuited) {
        return base;
      }
      if (n.optional && (base.missing || base.value.is_null())) {
        base.value = Value();
        base.missing = true;
        base.short_circuited = true;
        return base;
      }
      auto key = child(1);
      Present(base);
      Present(key);
      const Value* found = nullptr;
      std::string segment;
      if (auto obj = std::get_if<Value::Object>(&base.value.storage())) {
        auto k = std::get_if<std::string>(&key.value.storage());
        if (!k) {
          Fail("TypeError: object key must be string");
        }
        segment = *k;
        auto i = obj->find(*k);
        if (i != obj->end()) {
          found = &i->second;
        }
      } else if (auto array = std::get_if<Value::Array>(&base.value.storage())) {
        double k = Number(key);
        if (std::trunc(k) != k) {
          Fail("TypeError: array index must be integer");
        }
        segment = std::to_string(static_cast<int64_t>(k));
        if (k >= 0 && k < static_cast<double>(array->size())) {
          found = &(*array)[static_cast<size_t>(k)];
        }
      } else {
        Fail("TypeError: member access needs object or array");
      }
      std::optional<std::string> path;
      if (base.path) {
        path = *base.path + "/" + Pointer(segment);
        RecordRead(*path);
      }
      return {found ? *found : Value(), !found, path};
    }
    if (n.kind == Node::Array || n.kind == Node::Object) {
      Value::Array array;
      Value::Object object;
      for (size_t i = 0; i < n.children.size(); ++i) {
        auto v = child(i);
        Present(v);
        if (n.kind == Node::Array) {
          array.push_back(std::move(v.value));
        } else {
          object.emplace(n.keys[i], std::move(v.value));
        }
      }
      return n.kind == Node::Array ? value(Value(std::move(array)))
                                   : value(Value(std::move(object)));
    }
    if (n.kind == Node::Conditional) {
      return child(Boolean(child(0)) ? 1 : 2);
    }
    if (n.kind == Node::Unary) {
      auto a = child(0);
      return n.name == "!" ? value(Value(!Boolean(a)))
                           : value(Value(n.name == "-" ? -Number(a) : Number(a)));
    }
    if (n.kind == Node::Binary) {
      auto a = child(0);
      auto& op = n.name;
      if (op == "??") {
        return a.missing || a.value.is_null() ? child(1) : a;
      }
      if (op == "&&") {
        return value(Value(Boolean(a) && Boolean(child(1))));
      }
      if (op == "||") {
        return value(Value(Boolean(a) || Boolean(child(1))));
      }
      auto b = child(1);
      Present(a);
      Present(b);
      if (op == "==" || op == "!=") {
        return value(Value(Equal(a.value, b.value) == (op == "==")));
      }
      double x = Number(a);
      double y = Number(b);
      if (op == "<") {
        return value(Value(x < y));
      }
      if (op == "<=") {
        return value(Value(x <= y));
      }
      if (op == ">") {
        return value(Value(x > y));
      }
      if (op == ">=") {
        return value(Value(x >= y));
      }
      if ((op == "/" || op == "%") && y == 0) {
        Fail("ArithmeticError: division by zero");
      }
      double d = op == "+"   ? x + y
                 : op == "-" ? x - y
                 : op == "*" ? x * y
                 : op == "/" ? x / y
                             : std::fmod(x, y);
      NumberPolicy(d);
      return value(Value(d));
    }
    std::vector<ReadValue> args;
    for (size_t i = 0; i < n.children.size(); ++i) {
      args.push_back(Run(*n.children[i], depth + 1, n.name == "len"));
      Present(args.back());
    }
    if (n.name == "len") {
      auto& v = args[0].value.storage();
      size_t count;
      if (auto s = std::get_if<std::string>(&v)) {
        count = Scalars(*s);
      } else if (auto a = std::get_if<Value::Array>(&v)) {
        count = a->size();
      } else if (auto o = std::get_if<Value::Object>(&v)) {
        count = o->size();
      } else {
        Fail("TypeError: len expects string, array or object");
      }
      return value(Value(static_cast<double>(count)));
    }
    if (n.name == "concat") {
      std::string s;
      for (auto& a : args) {
        auto p = std::get_if<std::string>(&a.value.storage());
        if (!p) {
          Fail("TypeError: concat expects strings");
        }
        if (s.size() + p->size() > limits.string_bytes) {
          Fail("BudgetError: concat size");
        }
        s += *p;
      }
      return value(Value(std::move(s)));
    }
    double d = Number(args[0]);
    if (n.name == "abs") {
      d = std::abs(d);
    } else {
      for (size_t i = 1; i < args.size(); ++i) {
        double b = Number(args[i]);
        d = n.name == "min" ? std::min(d, b) : std::max(d, b);
      }
    }
    return value(Value(d));
  }
};

namespace {

void CheckDepth(const Node& n, size_t max, size_t depth = 0) {
  if (depth > max) {
    Fail("BudgetError: AST depth", n.line, n.column);
  }
  for (auto& child : n.children) {
    CheckDepth(*child, max, depth + 1);
  }
}
// Schema-free inference rejects provable type errors, including unreachable branches.
// Data-path types remain unknown until evaluation (a future Schema checker can refine them).
enum class Type { Unknown, Null, Bool, Number, String, Array, Object };

Type Infer(const Node& n) {
  std::vector<Type> types;
  for (auto& child : n.children) {
    types.push_back(Infer(*child));
  }
  auto require = [&](Type actual, Type expected) {
    if (actual != Type::Unknown && actual != expected) {
      Fail("TypeError: incompatible operand", n.line, n.column);
    }
  };
  switch (n.kind) {
    case Node::Literal:
      return static_cast<Type>(n.literal.storage().index() + 1);
    case Node::Identifier:
      return Type::Unknown;
    case Node::Array:
      return Type::Array;
    case Node::Object:
      return Type::Object;
    case Node::Access:
      if (n.optional && types[0] == Type::Null) {
        return Type::Unknown;
      }
      if (types[0] == Type::Object) {
        require(types[1], Type::String);
      } else if (types[0] == Type::Array) {
        require(types[1], Type::Number);
      } else if (types[0] != Type::Unknown) {
        Fail("TypeError: invalid member access", n.line, n.column);
      }
      return Type::Unknown;
    case Node::Chain:
      return types[0];
    case Node::Unary:
      require(types[0], n.name == "!" ? Type::Bool : Type::Number);
      return n.name == "!" ? Type::Bool : Type::Number;
    case Node::Conditional:
      require(types[0], Type::Bool);
      return types[1] == types[2] ? types[1] : Type::Unknown;
    case Node::Binary:
      if (n.name == "??") {
        return types[0] == Type::Null ? types[1] : Type::Unknown;
      }
      if (n.name == "==" || n.name == "!=") {
        return Type::Bool;
      }
      if (n.name == "&&" || n.name == "||") {
        require(types[0], Type::Bool);
        require(types[1], Type::Bool);
        return Type::Bool;
      }
      require(types[0], Type::Number);
      require(types[1], Type::Number);
      return n.name == "<" || n.name == "<=" || n.name == ">" || n.name == ">=" ? Type::Bool
                                                                                : Type::Number;
    case Node::Call:
      if (n.name == "len") {
        if (types[0] != Type::Unknown && types[0] != Type::String && types[0] != Type::Array &&
            types[0] != Type::Object) {
          Fail("TypeError: invalid len argument", n.line, n.column);
        }
      } else {
        for (auto type : types) {
          require(type, n.name == "concat" ? Type::String : Type::Number);
        }
      }
      return n.name == "concat" ? Type::String : Type::Number;
  }
  return Type::Unknown;
}

std::vector<std::string> MemberPath(const Node& root) {
  const Node* member = &root;
  std::vector<std::string> path;
  while (member->kind == Node::Access && !member->optional) {
    const auto& key = *member->children[1];
    const auto* text = std::get_if<std::string>(&key.literal.storage());
    if (key.kind != Node::Literal || !text) {
      break;
    }
    path.push_back(*text);
    member = member->children[0].get();
  }
  if (member->kind == Node::Identifier) {
    path.push_back(member->name);
    std::reverse(path.begin(), path.end());
    return path;
  }
  return {};
}

void WriteNode(wire::Writer& w, const Node& n) {
  w.Put(n.kind | (n.optional ? 128 : 0), 1);
  w.Var(n.line);
  w.Var(n.column);
  switch (n.kind) {
    case Node::Literal: {
      auto& v = n.literal.storage();
      w.Put(v.index(), 1);
      if (auto b = std::get_if<bool>(&v)) {
        w.Put(*b, 1);
      }
      if (auto d = std::get_if<double>(&v)) {
        w.Put(std::bit_cast<uint64_t>(*d), 8);
      }
      if (auto s = std::get_if<std::string>(&v)) {
        w.Text(*s);
      }
      break;
    }
    case Node::Unary:
    case Node::Binary:
    case Node::Identifier:
    case Node::Call:
      w.Text(n.name);
      break;
    default:
      break;
  }
  w.Var(n.children.size());
  for (auto& key : n.keys) {
    w.Text(key);
  }
  for (auto& child : n.children) {
    WriteNode(w, *child);
  }
}

N ReadNode(wire::Reader& r, size_t& remaining, size_t depth) {
  wire::Require(remaining && depth <= 64, "binary AST budget exceeded");
  --remaining;
  auto tag = r.Get(1);
  wire::Require((tag & 127) <= Node::Conditional && (tag < 128 || tag == (128 | Node::Access)),
                "invalid AST opcode");
  auto n = std::make_unique<Node>();
  n->kind = static_cast<Node::Kind>(tag & 127);
  n->optional = tag >= 128;
  n->line = r.Var();
  n->column = r.Var();
  auto text = [&] {
    auto s = r.Text();
    Scalars(s);
    return std::string(s);
  };
  if (n->kind == Node::Literal) {
    switch (r.Get(1)) {
      case 0:
        break;
      case 1: {
        auto b = r.Get(1);
        wire::Require(b <= 1, "invalid boolean");
        n->literal = Value(bool(b));
        break;
      }
      case 2: {
        auto d = std::bit_cast<double>(r.Get(8));
        NumberPolicy(d);
        n->literal = Value(d);
        break;
      }
      case 3:
        n->literal = Value(text());
        break;
      default:
        Fail("invalid binary literal");
    }
  }
  if (n->kind == Node::Identifier || n->kind == Node::Call || n->kind == Node::Binary ||
      n->kind == Node::Unary) {
    n->name = text();
  }
  auto count = r.Var();
  wire::Require(count <= remaining, "invalid AST child count");
  auto named = [&](std::initializer_list<std::string_view> names) {
    return std::find(names.begin(), names.end(), n->name) != names.end();
  };
  bool valid = false;
  switch (n->kind) {
    case Node::Literal:
    case Node::Identifier:
      valid = count == 0;
      break;
    case Node::Access:
      valid = count == 2;
      break;
    case Node::Binary:
      valid = count == 2 &&
              named({"??", "||", "&&", "==", "!=", "<", "<=", ">", ">=", "+", "-", "*", "/", "%"});
      break;
    case Node::Unary:
      valid = count == 1 && named({"!", "-", "+"});
      break;
    case Node::Chain:
      valid = count == 1;
      break;
    case Node::Conditional:
      valid = count == 3;
      break;
    case Node::Call:
      valid = (count == 1 && named({"len", "abs"})) || (count && named({"concat", "max", "min"}));
      break;
    case Node::Array:
      valid = true;
      break;
    case Node::Object: {
      std::set<std::string> keys;
      for (size_t i = 0; i < count; ++i) {
        auto key = text();
        wire::Require(keys.insert(key).second, "duplicate AST object key");
        n->keys.push_back(std::move(key));
      }
      valid = true;
      break;
    }
  }
  wire::Require(valid, "invalid AST operands");
  for (size_t i = 0; i < count; ++i) {
    n->children.push_back(ReadNode(r, remaining, depth + 1));
  }
  return n;
}

// Computed access subscribes to its base. Both conditional branches are included.
void Dependencies(const Node& n, std::set<std::string>& paths) {
  auto keys = MemberPath(n);
  if (!keys.empty()) {
    std::string path;
    for (auto& key : keys) {
      path += "/" + Pointer(key);
    }
    paths.insert(std::move(path));
  } else {
    for (auto& child : n.children) {
      Dependencies(*child, paths);
    }
  }
}
}  // namespace

struct CompiledExpression::Impl {
  N root;
  std::vector<std::string> static_member_path;
  std::optional<std::set<std::string>> dependencies;
  ExpressionLimits limits;
};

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
    Infer(*impl->root);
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
    auto root = Parser(source, limits).Parse();
    CheckDepth(*root, limits.depth);
    Infer(*root);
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

Status CompiledExpression::Evaluate(const Value& context, ExpressionResult* output) const {
  return EvaluateImpl(context, output, nullptr);
}

Status CompiledExpression::Evaluate(const Value& context, ExpressionResult* output,
                                    ExpressionInputCache& cache) const {
  return EvaluateImpl(context, output, &cache);
}

Status CompiledExpression::EvaluateValidated(const Value& context, ExpressionResult* output) const {
  return EvaluateImpl(context, output, nullptr, true);
}

Status CompiledExpression::EvaluateValidated(const Value& context, ExpressionResult* output,
                                             std::vector<std::string>& reads) const {
  return EvaluateImpl(context, output, nullptr, true, &reads);
}

Status CompiledExpression::EvaluateImpl(const Value& context, ExpressionResult* output,
                                        ExpressionInputCache* cache, bool validated,
                                        std::vector<std::string>* reads) const {
  if (!output) {
    return Status::InvalidArgument("null output");
  }
  *output = {};
  try {
    if (!std::holds_alternative<Value::Object>(context.storage())) {
      Fail("TypeError: context must be object");
    }
    ExpressionEvaluator evaluator{impl_->limits, context, *output, reads};
    if (!validated) {
      // Standalone callers may supply arbitrary Values, including invalid UTF-8
      // and unsafe numbers. Validate their input independently of AST work.
      // Explicit input limits retain their context-plus-evaluation semantics.
      const ExpressionLimits defaults;
      const auto& limits = impl_->limits;
      if (limits.value_nodes != defaults.value_nodes ||
          limits.string_bytes != defaults.string_bytes || limits.depth != defaults.depth) {
        evaluator.Scan(context, 0, cache);
      } else {
        auto input_limits = limits;
        input_limits.value_nodes = kMaxDataNodes;
        input_limits.string_bytes = kMaxJsonBytes;
        ExpressionEvaluator input{input_limits, context, *output};
        input.Scan(context, 0, cache);
      }
    }
    auto result = evaluator.Run(*impl_->root);
    evaluator.Present(result);
    output->value = std::move(result.value);
    return Status::Ok();
  } catch (const Failure& f) {
    return Status::InvalidArgument(f.message);
  } catch (const std::exception&) {
    return Status::Internal("expression evaluation failure");
  } catch (...) {
    return Status::Internal("unknown expression evaluation failure");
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
