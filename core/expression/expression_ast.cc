#include <algorithm>
#include <bit>

#include "core/base/binary_io.h"
#include "core/expression/expression_internal.h"

namespace templatex::expression_internal {

std::string Pointer(std::string_view key) {
  std::string s;
  for (char c : key) {
    s += c == '~' ? "~0" : c == '/' ? "~1" : std::string(1, c);
  }
  return s;
}

void CheckDepth(const Node& n, size_t max, size_t depth) {
  if (depth > max) {
    Fail("BudgetError: AST depth", n.line, n.column);
  }
  for (auto& child : n.children) {
    CheckDepth(*child, max, depth + 1);
  }
}

namespace {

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

}  // namespace

void CheckTypes(const Node& node) { Infer(node); }
std::vector<std::string> MemberPath(const Node& root) {
  const Node* member = &root;
  std::vector<std::string> path;
  while (member->kind == Node::Access && !member->optional) {
    const auto& key = *member->children[1];
    const auto* text = key.literal.As<std::string>();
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
      std::set<std::string, std::less<>> keys;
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

}  // namespace templatex::expression_internal
