#include <algorithm>
#include <cmath>

#include "core/expression/expression_internal.h"

namespace templatex {

using namespace expression_internal;

struct ExpressionEvaluator {
  struct ReadValue {
    Value value;
    bool missing = false;
    std::optional<std::string> path;
    bool short_circuited = false;
  };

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
    if (auto p = v.As<double>()) {
      NumberPolicy(*p);
    }
    if (auto p = v.As<std::string>()) {
      bytes += p->size();
      if (bytes > limits.string_bytes) {
        Fail("BudgetError: string bytes");
      }
      Scalars(*p);
    }
    if (auto p = v.As<Value::Array>()) {
      for (auto& item : *p) {
        Scan(item, depth + 1);
      }
    }
    if (auto p = v.As<Value::Object>()) {
      for (auto& [key, item] : *p) {
        bytes += key.size();
        if (bytes > limits.string_bytes) {
          Fail("BudgetError: string bytes");
        }
        Scalars(key);
        if (input_cache && key == "data" && item.Is<Value::Object>()) {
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
    auto p = v.value.As<double>();
    if (!p) {
      Fail("TypeError: expected number");
    }
    return *p;
  }

  bool Boolean(const ReadValue& v) {
    Present(v);
    auto p = v.value.As<bool>();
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
    if (auto p = a.As<bool>()) {
      return *p == *b.As<bool>();
    }
    if (auto p = a.As<double>()) {
      return *p == *b.As<double>();
    }
    if (auto p = a.As<std::string>()) {
      return *p == *b.As<std::string>();
    }
    if (auto p = a.As<Value::Array>()) {
      auto& q = *b.As<Value::Array>();
      if (p->size() != q.size()) {
        return false;
      }
      for (size_t i = 0; i < p->size(); ++i) {
        if (!Equal((*p)[i], q[i])) {
          return false;
        }
      }
    } else {
      auto& object = *a.As<Value::Object>();
      auto& q = *b.As<Value::Object>();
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
      if (receiver && v.path && (v.value.Is<Value::Object>() || v.value.Is<Value::Array>())) {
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
      auto& obj = *context.As<Value::Object>();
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
      if (auto obj = base.value.As<Value::Object>()) {
        auto k = key.value.As<std::string>();
        if (!k) {
          Fail("TypeError: object key must be string");
        }
        segment = *k;
        auto i = obj->find(*k);
        if (i != obj->end()) {
          found = &i->second;
        }
      } else if (auto array = base.value.As<Value::Array>()) {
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
        auto p = a.value.As<std::string>();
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
    if (!context.Is<Value::Object>()) {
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

}  // namespace templatex
