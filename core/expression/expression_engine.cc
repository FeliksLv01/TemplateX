#include "core/expression/expression_engine.h"

#include <rapidjson/document.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <vector>

#include "HiExpressionLexer.h"
#include "HiExpressionParser.h"

namespace templatex {
namespace {
using Parser = templatex_expression_parser::HiExpressionParser;
using Lexer = templatex_expression_parser::HiExpressionLexer;
using Tree = antlr4::tree::ParseTree;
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
    if (c < 128) continue;
    size_t n = c >= 0xc2 && c <= 0xdf   ? 1
               : c >= 0xe0 && c <= 0xef ? 2
               : c >= 0xf0 && c <= 0xf4 ? 3
                                        : 0;
    if (!n || i + n > text.size()) Fail("UnicodeError: invalid UTF-8");
    unsigned cp = c & ((1u << (6 - n)) - 1);
    for (size_t j = 0; j < n; ++j) {
      unsigned char next = text[i++];
      if ((next & 0xc0) != 0x80) Fail("UnicodeError: invalid continuation");
      cp = (cp << 6) | (next & 63);
    }
    if (cp < (n == 1   ? 128u
              : n == 2 ? 2048u
                       : 65536u) ||
        cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff))
      Fail("UnicodeError: invalid scalar");
  }
  return count;
}
void AppendScalar(std::string& out, unsigned cp) {
  if (cp < 128)
    out += static_cast<char>(cp);
  else if (cp < 2048) {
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
    if (pos + 4 > s.size() - 1) Fail("UnicodeError: incomplete escape");
    for (size_t j = pos; j < pos + 4; ++j) {
      char c = s[j];
      unsigned v = c >= '0' && c <= '9'   ? c - '0'
                   : c >= 'a' && c <= 'f' ? c - 'a' + 10
                   : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                          : 16;
      if (v == 16) Fail("UnicodeError: invalid escape");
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
          if (i + 6 >= s.size() || s[i + 1] != '\\' || s[i + 2] != 'u')
            Fail("UnicodeError: unpaired surrogate");
          unsigned low = hex(i + 3);
          if (low < 0xdc00 || low > 0xdfff) Fail("UnicodeError: unpaired surrogate");
          cp = 0x10000 + ((cp - 0xd800) << 10) + low - 0xdc00;
          i += 6;
        } else if (cp >= 0xdc00 && cp <= 0xdfff)
          Fail("UnicodeError: unpaired surrogate");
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
  if (!std::isfinite(n)) Fail("ArithmeticError: non-finite number");
  if (std::trunc(n) == n && std::abs(n) > 9007199254740991.0)
    Fail("ArithmeticError: unsafe integer");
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
  size_t line = 1, column = 0;
};
using N = std::unique_ptr<Node>;
struct Builder {
  const ExpressionLimits& limits;
  size_t nodes = 0;
  N Make(Node::Kind kind, Tree* t, std::string name = {}) {
    if (++nodes > limits.ast_nodes) Fail("BudgetError: AST nodes");
    auto n = std::make_unique<Node>();
    n->kind = kind;
    n->name = std::move(name);
    auto rule = dynamic_cast<antlr4::ParserRuleContext*>(t);
    if (rule) {
      n->line = rule->getStart()->getLine();
      n->column = rule->getStart()->getCharPositionInLine();
    }
    return n;
  }
  N Build(Tree* t, size_t depth = 0) {
    if (depth > limits.depth) Fail("BudgetError: AST depth");
    auto r = dynamic_cast<antlr4::ParserRuleContext*>(t);
    if (!r) Fail("InternalError: expected rule");
    auto& c = r->children;
    if (r->getRuleIndex() == Parser::RulePrimary) {
      auto p = static_cast<Parser::PrimaryContext*>(r);
      if (p->expression()) return Build(p->expression(), depth + 1);
      if (p->Identifier()) {
        auto n = Make(c.size() == 1 ? Node::Identifier : Node::Call, t, p->Identifier()->getText());
        if (p->arguments())
          for (auto a : p->arguments()->expression()) n->children.push_back(Build(a, depth + 1));
        if (n->kind == Node::Call && (n->name != "len" && n->name != "concat" && n->name != "min" &&
                                      n->name != "max" && n->name != "abs"))
          Fail("UnknownFunction: " + n->name, n->line, n->column);
        if (n->kind == Node::Call &&
            ((n->name == "len" || n->name == "abs") ? n->children.size() != 1
                                                    : n->children.empty()))
          Fail("ArityError: " + n->name, n->line, n->column);
        return n;
      }
      auto first = c.front()->getText();
      if (first == "[" || first == "{") {
        auto n = Make(first == "[" ? Node::Array : Node::Object, t);
        if (p->arguments())
          for (auto a : p->arguments()->expression()) n->children.push_back(Build(a, depth + 1));
        std::set<std::string> keys;
        if (p->members())
          for (auto m : p->members()->member()) {
            auto key = Decode(m->String()->getText());
            if (!keys.insert(key).second) Fail("DuplicateKey: " + key, n->line, n->column);
            n->keys.push_back(key);
            n->children.push_back(Build(m->expression(), depth + 1));
          }
        return n;
      }
      auto n = Make(Node::Literal, t);
      if (p->String())
        n->literal = Value(Decode(first));
      else if (p->Number()) {
        templatex_rapidjson::Document parsed;
        parsed.Parse<templatex_rapidjson::kParseFullPrecisionFlag>(first.data(), first.size());
        if (parsed.HasParseError() || !parsed.IsNumber())
          Fail("ArithmeticError: invalid number", n->line, n->column);
        double d = parsed.GetDouble();
        NumberPolicy(d);
        n->literal = Value(d);
      } else if (first != "null")
        n->literal = Value(first == "true");
      return n;
    }
    if (r->getRuleIndex() == Parser::RulePostfix) {
      auto base = Build(c[0], depth);
      bool has_optional = false;
      for (size_t i = 1; i < c.size();) {
        auto n = Make(Node::Access, t);
        n->optional = c[i]->getText() == "?.";
        has_optional |= n->optional;
        if (n->optional) ++i;
        n->children.push_back(std::move(base));
        if (c[i]->getText() == "." || (n->optional && c[i]->getText() != "[")) {
          auto key = Make(Node::Literal, t);
          key->literal = Value(c[i + (n->optional ? 0 : 1)]->getText());
          n->children.push_back(std::move(key));
          i += n->optional ? 1 : 2;
        } else {
          n->children.push_back(Build(c[i + 1], depth + 1));
          i += 3;
        }
        base = std::move(n);
      }
      // One postfix is one continuous chain. Parenthesized expressions build their
      // own Chain node, so their short-circuit marker cannot escape the group.
      if (has_optional) {
        auto chain = Make(Node::Chain, t);
        chain->children.push_back(std::move(base));
        return chain;
      }
      return base;
    }
    if (r->getRuleIndex() == Parser::RuleUnary && c.size() == 2) {
      auto n = Make(Node::Unary, t, c[0]->getText());
      n->children.push_back(Build(c[1], depth + 1));
      return n;
    }
    if (r->getRuleIndex() == Parser::RuleConditional && c.size() == 5) {
      auto n = Make(Node::Conditional, t);
      for (size_t i : {0u, 2u, 4u}) n->children.push_back(Build(c[i], depth + 1));
      return n;
    }
    auto base = Build(c[0], depth);
    if (r->getRuleIndex() == Parser::RuleParse) return base;
    for (size_t i = 1; i + 1 < c.size(); i += 2) {
      auto n = Make(Node::Binary, t, c[i]->getText());
      n->children.push_back(std::move(base));
      n->children.push_back(Build(c[i + 1], depth + 1));
      base = std::move(n);
    }
    return base;
  }
};
struct Listener : antlr4::BaseErrorListener {
  void syntaxError(antlr4::Recognizer*, antlr4::Token*, size_t line, size_t column,
                   const std::string&, std::exception_ptr) override {
    Fail("SyntaxError", line, column);
  }
};
std::string Pointer(std::string_view key) {
  std::string s;
  for (char c : key) s += c == '~' ? "~0" : c == '/' ? "~1" : std::string(1, c);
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
  size_t value_nodes = 0, bytes = 0;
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
    const size_t previous_nodes = value_nodes, previous_bytes = bytes;
    Scan(data, 1);
    cache.data_ = data;
    cache.nodes_ = value_nodes - previous_nodes;
    cache.bytes_ = bytes - previous_bytes;
    cache.depth_limit_ = limits.depth;
  }
  void Scan(const Value& v, size_t depth = 0, ExpressionInputCache* input_cache = nullptr) {
    if (++value_nodes > limits.value_nodes || depth > limits.depth)
      Fail("BudgetError: value nodes/depth");
    if (auto p = std::get_if<double>(&v.storage())) NumberPolicy(*p);
    if (auto p = std::get_if<std::string>(&v.storage())) {
      bytes += p->size();
      if (bytes > limits.string_bytes) Fail("BudgetError: string bytes");
      Scalars(*p);
    }
    if (auto p = std::get_if<Value::Array>(&v.storage()))
      for (auto& item : *p) Scan(item, depth + 1);
    if (auto p = std::get_if<Value::Object>(&v.storage()))
      for (auto& [key, item] : *p) {
        bytes += key.size();
        if (bytes > limits.string_bytes) Fail("BudgetError: string bytes");
        Scalars(key);
        if (input_cache && key == "data" && std::holds_alternative<Value::Object>(item.storage()))
          ScanData(item, *input_cache);
        else
          Scan(item, depth + 1);
      }
  }
  void Present(const ReadValue& v) {
    if (v.missing) Fail("MissingError: missing value");
  }
  double Number(const ReadValue& v) {
    Present(v);
    auto p = std::get_if<double>(&v.value.storage());
    if (!p) Fail("TypeError: expected number");
    return *p;
  }
  bool Boolean(const ReadValue& v) {
    Present(v);
    auto p = std::get_if<bool>(&v.value.storage());
    if (!p) Fail("TypeError: expected bool");
    return *p;
  }
  bool Equal(const Value& a, const Value& b) {
    if (++result.steps > limits.steps) Fail("BudgetError: comparison steps");
    if (a.storage().index() != b.storage().index()) return false;
    if (a.is_null()) return true;
    if (auto p = std::get_if<bool>(&a.storage())) return *p == std::get<bool>(b.storage());
    if (auto p = std::get_if<double>(&a.storage())) return *p == std::get<double>(b.storage());
    if (auto p = std::get_if<std::string>(&a.storage()))
      return *p == std::get<std::string>(b.storage());
    if (auto p = std::get_if<Value::Array>(&a.storage())) {
      auto& q = std::get<Value::Array>(b.storage());
      if (p->size() != q.size()) return false;
      for (size_t i = 0; i < p->size(); ++i)
        if (!Equal((*p)[i], q[i])) return false;
    } else {
      auto& object = std::get<Value::Object>(a.storage());
      auto& q = std::get<Value::Object>(b.storage());
      if (object.size() != q.size()) return false;
      auto i = object.begin(), j = q.begin();
      for (; i != object.end(); ++i, ++j)
        if (i->first != j->first || !Equal(i->second, j->second)) return false;
    }
    return true;
  }
  ReadValue Run(const Node& n, size_t depth = 0, bool receiver = false) {
    if (++result.steps > limits.steps || depth > limits.depth)
      Fail("BudgetError: evaluation steps/depth", n.line, n.column);
    try {
      auto v = Eval(n, depth, receiver);
      if (receiver && v.path &&
          (std::holds_alternative<Value::Object>(v.value.storage()) ||
           std::holds_alternative<Value::Array>(v.value.storage()))) {
        if (++value_nodes > limits.value_nodes) Fail("BudgetError: value nodes/depth");
      } else
        Scan(v.value);
      return v;
    } catch (const Failure& f) {
      // Preserve the innermost AST location; helpers use an unlocated default.
      auto message = f.message;
      if (message.ends_with(" at 1:0"))
        message = message.substr(0, message.size() - 7) + " at " + std::to_string(n.line) + ":" +
                  std::to_string(n.column);
      throw Failure{std::move(message)};
    }
  }
  ReadValue Eval(const Node& n, size_t depth, bool receiver) {
    auto child = [&](size_t i) { return Run(*n.children[i], depth + 1); };
    auto value = [](Value v) { return ReadValue{std::move(v), false, std::nullopt}; };
    if (n.kind == Node::Literal) return value(n.literal);
    if (n.kind == Node::Identifier) {
      auto& obj = std::get<Value::Object>(context.storage());
      auto i = obj.find(n.name);
      auto path = "/" + Pointer(n.name);
      result.reads.insert(path);
      return {i == obj.end() ? Value() : i->second, i == obj.end(), path};
    }
    if (n.kind == Node::Chain) {
      auto base = Run(*n.children[0], depth + 1, receiver);
      base.short_circuited = false;
      return base;
    }
    if (n.kind == Node::Access) {
      auto base = Run(*n.children[0], depth + 1, true);
      if (base.short_circuited) return base;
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
        if (!k) Fail("TypeError: object key must be string");
        segment = *k;
        auto i = obj->find(*k);
        if (i != obj->end()) found = &i->second;
      } else if (auto array = std::get_if<Value::Array>(&base.value.storage())) {
        double k = Number(key);
        if (std::trunc(k) != k) Fail("TypeError: array index must be integer");
        segment = std::to_string(static_cast<int64_t>(k));
        if (k >= 0 && k < static_cast<double>(array->size()))
          found = &(*array)[static_cast<size_t>(k)];
      } else
        Fail("TypeError: member access needs object or array");
      std::optional<std::string> path;
      if (base.path) {
        path = *base.path + "/" + Pointer(segment);
        result.reads.insert(*path);
      }
      return {found ? *found : Value(), !found, path};
    }
    if (n.kind == Node::Array || n.kind == Node::Object) {
      Value::Array array;
      Value::Object object;
      for (size_t i = 0; i < n.children.size(); ++i) {
        auto v = child(i);
        Present(v);
        if (n.kind == Node::Array)
          array.push_back(std::move(v.value));
        else
          object.emplace(n.keys[i], std::move(v.value));
      }
      return n.kind == Node::Array ? value(Value(std::move(array)))
                                   : value(Value(std::move(object)));
    }
    if (n.kind == Node::Conditional) return child(Boolean(child(0)) ? 1 : 2);
    if (n.kind == Node::Unary) {
      auto a = child(0);
      return n.name == "!" ? value(Value(!Boolean(a)))
                           : value(Value(n.name == "-" ? -Number(a) : Number(a)));
    }
    if (n.kind == Node::Binary) {
      auto a = child(0);
      auto& op = n.name;
      if (op == "??") return a.missing || a.value.is_null() ? child(1) : a;
      if (op == "&&") return value(Value(Boolean(a) && Boolean(child(1))));
      if (op == "||") return value(Value(Boolean(a) || Boolean(child(1))));
      auto b = child(1);
      Present(a);
      Present(b);
      if (op == "==" || op == "!=") return value(Value(Equal(a.value, b.value) == (op == "==")));
      double x = Number(a), y = Number(b);
      if (op == "<") return value(Value(x < y));
      if (op == "<=") return value(Value(x <= y));
      if (op == ">") return value(Value(x > y));
      if (op == ">=") return value(Value(x >= y));
      if ((op == "/" || op == "%") && y == 0) Fail("ArithmeticError: division by zero");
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
      if (auto s = std::get_if<std::string>(&v))
        count = Scalars(*s);
      else if (auto a = std::get_if<Value::Array>(&v))
        count = a->size();
      else if (auto o = std::get_if<Value::Object>(&v))
        count = o->size();
      else
        Fail("TypeError: len expects string, array or object");
      return value(Value(static_cast<double>(count)));
    }
    if (n.name == "concat") {
      std::string s;
      for (auto& a : args) {
        auto p = std::get_if<std::string>(&a.value.storage());
        if (!p) Fail("TypeError: concat expects strings");
        if (s.size() + p->size() > limits.string_bytes) Fail("BudgetError: concat size");
        s += *p;
      }
      return value(Value(std::move(s)));
    }
    double d = Number(args[0]);
    if (n.name == "abs")
      d = std::abs(d);
    else
      for (size_t i = 1; i < args.size(); ++i) {
        double b = Number(args[i]);
        d = n.name == "min" ? std::min(d, b) : std::max(d, b);
      }
    return value(Value(d));
  }
};

namespace {

void CheckDepth(const Node& n, size_t max, size_t depth = 0) {
  if (depth > max) Fail("BudgetError: AST depth", n.line, n.column);
  for (auto& child : n.children) CheckDepth(*child, max, depth + 1);
}
// Schema-free inference rejects provable type errors, including unreachable branches.
// Data-path types remain unknown until evaluation (a future Schema checker can refine them).
enum class Type { Unknown, Null, Bool, Number, String, Array, Object };
Type Infer(const Node& n) {
  std::vector<Type> types;
  for (auto& child : n.children) types.push_back(Infer(*child));
  auto require = [&](Type actual, Type expected) {
    if (actual != Type::Unknown && actual != expected)
      Fail("TypeError: incompatible operand", n.line, n.column);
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
      if (n.optional && types[0] == Type::Null) return Type::Unknown;
      if (types[0] == Type::Object)
        require(types[1], Type::String);
      else if (types[0] == Type::Array)
        require(types[1], Type::Number);
      else if (types[0] != Type::Unknown)
        Fail("TypeError: invalid member access", n.line, n.column);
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
      if (n.name == "??") return types[0] == Type::Null ? types[1] : Type::Unknown;
      if (n.name == "==" || n.name == "!=") return Type::Bool;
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
            types[0] != Type::Object)
          Fail("TypeError: invalid len argument", n.line, n.column);
      } else
        for (auto type : types) require(type, n.name == "concat" ? Type::String : Type::Number);
      return n.name == "concat" ? Type::String : Type::Number;
  }
  return Type::Unknown;
}
}  // namespace

struct CompiledExpression::Impl {
  N root;
  std::vector<std::string> static_member_path;
  ExpressionLimits limits;
};
CompiledExpression::CompiledExpression(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}
CompiledExpression::~CompiledExpression() = default;

const std::vector<std::string>& CompiledExpression::StaticMemberPath() const {
  return impl_->static_member_path;
}

Status CompiledExpression::Compile(std::string_view source,
                                   std::shared_ptr<const CompiledExpression>* output,
                                   ExpressionLimits limits) {
  if (!output) return Status::InvalidArgument("null output");
  try {
    // Hard ceilings protect ANTLR recursion before an AST exists; callers may tighten them.
    if (limits.source_bytes > 8192 || limits.tokens > 512 || limits.depth > 64 ||
        limits.ast_nodes > 512)
      Fail("BudgetError: compile limits exceed hard ceiling");
    if (source.size() > limits.source_bytes) Fail("BudgetError: source bytes");
    Scalars(source);
    antlr4::ANTLRInputStream input{std::string(source)};
    Listener listener;
    Lexer lexer(&input);
    lexer.removeErrorListeners();
    lexer.addErrorListener(&listener);
    antlr4::CommonTokenStream tokens(&lexer);
    tokens.fill();
    if (tokens.getTokens().size() > limits.tokens) Fail("BudgetError: tokens");
    size_t nesting = 0;
    for (auto t : tokens.getTokens()) {
      auto s = t->getText();
      if (s == "(" || s == "[" || s == "{") {
        if (++nesting > limits.depth) Fail("BudgetError: parser nesting");
      }
      if ((s == ")" || s == "]" || s == "}") && nesting) --nesting;
    }
    Parser parser(&tokens);
    parser.removeErrorListeners();
    parser.addErrorListener(&listener);
    auto tree = parser.parse();
    Builder builder{limits};
    auto root = builder.Build(tree);
    CheckDepth(*root, limits.depth);
    Infer(*root);
    auto impl = std::make_unique<Impl>();
    // Reuse the validated AST instead of reparsing source text in instance consumers.
    const Node* member = root.get();
    std::vector<std::string> path;
    while (member->kind == Node::Access && !member->optional) {
      const auto& key = *member->children[1];
      const auto* text = std::get_if<std::string>(&key.literal.storage());
      if (key.kind != Node::Literal || !text) break;
      path.push_back(*text);
      member = member->children[0].get();
    }
    if (member->kind == Node::Identifier) {
      path.push_back(member->name);
      std::reverse(path.begin(), path.end());
      impl->static_member_path = std::move(path);
    }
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
Status CompiledExpression::EvaluateImpl(const Value& context, ExpressionResult* output,
                                        ExpressionInputCache* cache, bool validated) const {
  if (!output) return Status::InvalidArgument("null output");
  *output = {};
  try {
    if (!std::holds_alternative<Value::Object>(context.storage()))
      Fail("TypeError: context must be object");
    ExpressionEvaluator evaluator{impl_->limits, context, *output};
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
    if (!result) return Status::InvalidArgument("null output");
    std::shared_ptr<const CompiledExpression> compiled;
    auto status = CompiledExpression::Compile(source, &compiled);
    if (!status.ok()) return status;
    ExpressionResult output;
    status = compiled->Evaluate(context, &output);
    if (status.ok()) *result = std::move(output.value);
    return status;
  }
};
}  // namespace
std::unique_ptr<ExpressionEngine> ExpressionEngine::Create() {
  return std::make_unique<DefaultEngine>();
}
}  // namespace templatex
