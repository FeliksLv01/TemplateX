#include <cstdlib>
#include <iostream>
#include <limits>

#include "core/expression/expression_engine.h"

using namespace templatex;

namespace {
int checks = 0;

void Check(bool condition, const std::string& message) {
  ++checks;
  if (!condition) {
    std::cerr << "FAIL: " << message << '\n';
    std::exit(1);
  }
}

Value Context() {
  return Value(Value::Object{
      {"form", Value(Value::Object{
                   {"quantity", Value(3.0)}, {"vip", Value(true)}, {"selected", Value(1.0)}})},
      {"server", Value(Value::Object{{"price", Value(12.5)},
                                     {"items", Value(Value::Array{Value(std::string("a")),
                                                                  Value(std::string("b"))})}})},
      {"item", Value(Value::Object{{"title", Value(std::string("标题"))}})}});
}

ExpressionResult Run(const std::string& source, const Value& context = Context()) {
  std::shared_ptr<const CompiledExpression> expression;
  auto status = CompiledExpression::Compile(source, &expression);
  Check(status.ok(), source + " compile: " + status.message());
  ExpressionResult result;
  status = expression->Evaluate(context, &result);
  Check(status.ok(), source + " evaluate: " + status.message());
  return result;
}

void Number(const std::string& source, double expected) {
  auto r = Run(source);
  auto n = std::get_if<double>(&r.value.storage());
  Check(n && *n == expected, source);
}

void Bool(const std::string& source, bool expected) {
  auto r = Run(source);
  auto n = std::get_if<bool>(&r.value.storage());
  Check(n && *n == expected, source);
}

void String(const std::string& source, std::string expected) {
  auto r = Run(source);
  auto n = std::get_if<std::string>(&r.value.storage());
  Check(n && *n == expected, source);
}

void Error(const std::string& source, std::string code, bool compile_error = false) {
  std::shared_ptr<const CompiledExpression> e;
  auto s = CompiledExpression::Compile(source, &e);
  if (!compile_error && s.ok()) {
    ExpressionResult r;
    s = e->Evaluate(Context(), &r);
  }
  Check(!s.ok() && s.message().find(code) != std::string::npos,
        source + " expected " + code + " got " + s.message());
}

void CheckCachedInput() {
  ExpressionInputCache cache;
  const Value data(Value::Object{{"rows", Value(Value::Array{Value(std::string("one"))})}});
  const Value context(Value::Object{{"data", data}, {"item", Value(3.0)}});
  auto compare = [&](const Value& input, ExpressionLimits limits, bool valid) {
    std::shared_ptr<const CompiledExpression> expr;
    Check(CompiledExpression::Compile("item", &expr, limits).ok(), "cache fixture compiles");
    ExpressionResult cached;
    ExpressionResult plain;
    auto expected = expr->Evaluate(input, &plain);
    auto actual = expr->Evaluate(input, &cached, cache);
    Check(actual.ok() == valid && actual.code() == expected.code() &&
              actual.message() == expected.message() && cached.value == plain.value &&
              cached.steps == plain.steps && cached.reads == plain.reads,
          "cached input matches uncached traversal");
  };
  compare(context, {}, true);
  compare(Value(Value::Object{{"data", data}, {"item", Value(4.0)}}), {}, true);
  ExpressionLimits limits;
  limits.depth = 2;
  compare(context, limits, false);
  limits = {};
  limits.value_nodes = 5;
  compare(context, limits, false);
  limits = {};
  limits.string_bytes = 10;
  compare(context, limits, false);
  compare(
      Value(Value::Object{{"data", Value(Value::Object{{"s", Value(std::string(1, char(0xff)))}})},
                          {"item", Value(3.0)}}),
      {}, false);
  compare(context, {}, true);
}
}  // namespace

int main() {
  CheckCachedInput();
  Bool("'1' == 1", false);
  Bool("false && (1 / 0 > 0)", false);
  Number("0 ?? 10", 0);
  Error("[] ? 1 : 2", "TypeError");
  String("null ?? 'x'", "x");
  String("form.missing ?? ''", "");
  Number("1 + 2 * 3", 7);
  Number("(1 + 2) * 3", 9);
  Number("10 - 3 - 2", 5);
  Number("20 / 2 / 2", 5);
  Number("-5 % 2", -1);
  Number("+1.25e2", 125);
  Number("server.price * form.quantity", 37.5);
  Bool("form.quantity >= 3 && !false", true);
  String("form.vip ? item.title : 'other'", "标题");
  String("server.items[form.selected]", "b");
  String("concat('hi', ' ', item.title)", "hi 标题");
  Number("len('中😀')", 2);
  Number("len('e\\u0301')", 2);
  String("'\\uD83D\\uDE00'", "😀");
  String("'a\\n\\t\\\'b'", "a\n\t'b");
  Number("len([1, 2, 3])", 3);
  Number("len({'a': 1, 'b': 2})", 2);
  Number("max(1, min(3, 2), abs(-9))", 9);
  Bool("{'a': [1, true], 'b': null} == {'b': null, 'a': [1, true]}", true);
  Bool("[1, 2] != [2, 1]", true);
  Bool("null == null", true);
  Bool("true || missing", true);
  Number(
      "\xef\xbb\xbf"
      "1",
      1);
  Number("1e-999", 0);
  Bool("1e-310 > 0", true);
  Error("0.00e311", "ArithmeticError", true);
  Number("false ? 1 / 0 : 8", 8);
  Number("true ? false ? 1 : 2 : 3", 2);
  Number("null ?? null ?? 3", 3);
  Bool("false ?? true", false);
  String("'' ?? 'fallback'", "");
  Number("server.items[-1] ?? 4", 4);
  Number("server.items[99] ?? 5", 5);
  String("{'a/b~c': 'ok'}['a/b~c']", "ok");
  Error("1 / 0", "ArithmeticError");
  Error("1 % 0", "ArithmeticError");
  Error("'a' + 'b'", "TypeError");
  Error("1 && true", "TypeError");
  Error("!null", "TypeError");
  Error("missing == null", "MissingError");
  Error("form.missing", "MissingError");
  Error("null.x", "TypeError");
  Error("server.items['0']", "TypeError");
  Error("server.items[1.2]", "TypeError");
  Error("form[1]", "TypeError");
  Error("'a' < 'b'", "TypeError");
  Error("len(1)", "TypeError");
  Error("concat('a', 1)", "TypeError");
  Error("[form.missing]", "MissingError");
  Error("false && (1 + 'x' > 0)", "TypeError", true);
  Error("{'a': 1, '\\u0061': 2}", "DuplicateKey", true);
  Error("'\\uD800'", "UnicodeError", true);
  Error("'\\uDC00'", "UnicodeError", true);
  Error("9007199254740992", "ArithmeticError", true);
  Error("1e999", "ArithmeticError", true);
  Error("9007199254740991 + 1", "ArithmeticError");
  for (auto source : {"", "1 +", "1 2", "form.x = 1", "foo()", "form.run()", "len()",
                      "1 ?? true || false", "true && false ?? 2", "@1"}) {
    Error(source,
          source == std::string("foo()")   ? "UnknownFunction"
          : source == std::string("len()") ? "ArityError"
                                           : "SyntaxError",
          true);
  }
  Number(
      "\xef\xbb\xbf"
      "1",
      1);
  Number("1e-999", 0);
  Bool("1e-310 > 0", true);
  Error("0.00e311", "ArithmeticError", true);
  Number("false ? 1 : true ? 2 : 3", 2);
  Number("2e+1 - 12 / 3 * 2 % 5", 17);
  Bool("(null ?? true) && (false || true)", true);
  for (auto source : {"null ?? true && false", "true || null ?? true", "1.true", "01", "1e+", "1.",
                      "'\\x20'", "{unquoted:1}", "[0,]", "len(1,)"}) {
    Error(source, "SyntaxError", true);
  }
  auto diagnostic = [](std::string_view source, ExpressionLimits limits, std::string expected) {
    std::shared_ptr<const CompiledExpression> expr;
    Check(CompiledExpression::Compile(source, &expr, limits).message() == expected, expected);
  };
  diagnostic("1 +\n '猫' @", {}, "SyntaxError at 2:5");
  diagnostic("unknown() +", {}, "SyntaxError at 1:11");
  ExpressionLimits tight;
  tight.tokens = 1;
  diagnostic("0", tight, "BudgetError: tokens at 1:0");
  tight = {};
  tight.ast_nodes = 2;
  diagnostic("a.b", tight, "BudgetError: AST nodes at 1:0");
  tight = {};
  tight.depth = 2;
  diagnostic("(((1)))", tight, "BudgetError: parser nesting at 1:0");
  diagnostic("((true)) ? 1 : 0", tight, "BudgetError: AST depth at 1:0");
  auto reads = Run("form.vip ? server.items[form.selected] : item.title").reads;
  Check(reads.contains("/form/vip") && reads.contains("/form/selected") &&
            reads.contains("/server/items/1") && !reads.contains("/item"),
        "branch dependencies");
  auto changed = Context();
  auto object = std::get<Value::Object>(changed.storage());
  object["form"] = Value(Value::Object{{"vip", Value(false)}});
  auto alternate = Run("form.vip ? server.items[form.selected] : item.title", Value(object));
  Check(alternate.reads.contains("/item/title") && !alternate.reads.contains("/server"),
        "dependency replacement");
  std::shared_ptr<const CompiledExpression> compiled;
  Check(CompiledExpression::Compile("form.missing", &compiled).ok(), "compile missing");
  ExpressionResult failed;
  Check(!compiled->Evaluate(Context(), &failed).ok() && failed.reads.contains("/form/missing"),
        "keep recovery dependencies");
  auto old = compiled;
  Check(!CompiledExpression::Compile("1+", &compiled).ok() && compiled == old,
        "compile output atomic");
  ExpressionLimits limits;
  limits.steps = 1;
  Check(CompiledExpression::Compile("1 + 2", &compiled, limits).ok(), "compile budget test");
  Check(!compiled->Evaluate(Value(Value::Object{}), &failed).ok(), "step budget");
  limits = {};
  limits.depth = 3;
  Check(!CompiledExpression::Compile("(((((1)))))", &compiled, limits).ok(), "parse depth budget");
  Check(!CompiledExpression::Compile(std::string(9000, '1'), &compiled).ok(), "source budget");
  std::string chain = "1";
  for (int i = 0; i < 70; ++i) {
    chain += "+1";
  }
  Check(!CompiledExpression::Compile(chain, &compiled).ok(), "left associative AST depth budget");
  Check(CompiledExpression::Compile("1", &compiled).ok(), "compile constant");
  Check(
      !compiled
           ->Evaluate(Value(Value::Object{{"bad", Value(std::numeric_limits<double>::infinity())}}),
                      &failed)
           .ok(),
      "finite context");
  Check(!compiled->Evaluate(Value(1.0), &failed).ok(), "object context required");
  Value large_context(Value::Object{
      {"data", Value(Value::Object{{"rows", Value(Value::Array{Value(std::string(70000, 'x'))})},
                                   {"title", Value(std::string("ok"))}})}});
  for (const auto* source : {"data.title", "len(data.rows)"}) {
    Check(CompiledExpression::Compile(source, &compiled).ok() &&
              compiled->EvaluateValidated(large_context, &failed).ok() &&
              compiled->Evaluate(large_context, &failed).ok(),
          "budget only the accessed value");
  }
  Check(CompiledExpression::Compile("data.rows[0]", &compiled).ok() &&
            !compiled->EvaluateValidated(large_context, &failed).ok(),
        "budget large accessed string");
  auto engine = ExpressionEngine::Create();
  Value result;
  Check(engine->Evaluate("1+2", Context(), &result).ok(), "compatibility API");
  Check(!engine->Evaluate("1", Context(), nullptr).ok(), "null output");
  Check(CompiledExpression::Compile("form.quantity + 1", &compiled).ok(), "compile once");
  for (int i = 0; i < 100; ++i) {
    Value input(
        Value::Object{{"form", Value(Value::Object{{"quantity", Value(static_cast<double>(i))}})}});
    ExpressionResult fresh;
    auto status = compiled->Evaluate(input, &fresh);
    Check(status.ok() && std::get<double>(fresh.value.storage()) == i + 1,
          "compiled AST reusable with fresh context");
  }
  limits = {};
  limits.tokens = 2;
  Check(!CompiledExpression::Compile("1+2", &compiled, limits).ok(), "token budget");
  limits = {};
  limits.ast_nodes = 2;
  Check(!CompiledExpression::Compile("1+2", &compiled, limits).ok(), "AST node budget");
  limits = {};
  limits.string_bytes = 3;
  Check(CompiledExpression::Compile("concat('ab', 'cd')", &compiled, limits).ok(),
        "compile string budget");
  Check(!compiled->Evaluate(Value(Value::Object{}), &failed).ok(), "string output budget");
  limits = {};
  limits.value_nodes = 2;
  Check(CompiledExpression::Compile("[1, 2, 3]", &compiled, limits).ok(), "compile value budget");
  Check(!compiled->Evaluate(Value(Value::Object{}), &failed).ok(), "value output budget");
  String("'\\u0000'", std::string(1, '\0'));
  Error(std::string("'\xc0\x80'"), "UnicodeError", true);
  Check(!CompiledExpression::Compile("1", nullptr).ok(), "null compile output");
  Check(CompiledExpression::Compile("form['a/b~c']", &compiled).ok(), "pointer compile");
  Check(!compiled->Evaluate(Context(), &failed).ok() && failed.reads.contains("/form/a~1b~0c"),
        "escaped dependency pointer");
  Check(!compiled->Evaluate(Context(), nullptr).ok(), "null evaluate output");
  // Invalid input recovery must not poison the next parser or retain a parse tree.
  for (int i = 0; i < 40; ++i) {
    Error("[1,", "SyntaxError", true);
    Number("1+2", 3);
  }
  String("form.user?.name ?? '未填写'", "未填写");
  String("server.items?.[form.selected] ?? 'none'", "b");
  String("missing?.user.name[1 / 0] ?? 'fallback'", "fallback");
  String("null?.user.name ?? 'fallback'", "fallback");
  String("null?.[1 / 0].name ?? 'fallback'", "fallback");
  String("({'user': {'name': 'Ada'}})?.user.name", "Ada");
  String("({'user': null}).user?.name ?? 'fallback'", "fallback");
  String("server.items?.[99]?.title ?? 'fallback'", "fallback");
  String("(missing?.user)?.name ?? 'fallback'", "fallback");
  String("(missing?.user ?? {'name': 'Ada'}).name", "Ada");
  Number("({'value': 0})?.value ?? 9", 0);
  Bool("({'value': false})?.value ?? true", false);
  String("({'value': ''})?.value ?? 'fallback'", "");
  Error("(missing?.user).name", "MissingError");
  Error("(null?.user).name", "MissingError");
  Error("({'user': null})?.user.name", "TypeError");
  Error("({})?.user.name", "MissingError");
  Error("missing.user?.name", "MissingError");
  Error("(true ? missing?.user : {}).name", "MissingError");
  Error("missing?.user", "MissingError");
  Error("form?.[1]", "TypeError");
  Error("server.items?.['0']", "TypeError");
  Error("1?.name", "TypeError", true);
  Error("false?.name", "TypeError", true);
  Error("null?.[1 + 'x']", "TypeError", true);
  for (auto source :
       {"form?.", "form?.[]", "form?.()", "len?.(form)", "form?.user()", "form? .user"}) {
    Error(source, "SyntaxError", true);
  }
  Check(
      CompiledExpression::Compile("server.items?.[form.selected]?.title ?? 'none'", &compiled).ok(),
      "compile optional dependency test");
  Value absent(Value::Object{{"server", Value(Value::Object{{"items", Value()}})}});
  ExpressionResult optional_result;
  Check(compiled->Evaluate(absent, &optional_result).ok(), "optional missing receiver");
  Check(optional_result.reads == std::set<std::string>{"/server", "/server/items"},
        "skip optional index and all remaining chain dependencies");
  Value ready(Value::Object{
      {"server", Value(Value::Object{{"items", Value(Value::Array{Value(Value::Object{
                                                   {"title", Value(std::string("ready"))}})})}})},
      {"form", Value(Value::Object{{"selected", Value(0.0)}})}});
  Check(compiled->Evaluate(ready, &optional_result).ok() &&
            std::get<std::string>(optional_result.value.storage()) == "ready",
        "optional receiver restored");
  Check(optional_result.reads.contains("/form/selected") &&
            optional_result.reads.contains("/server/items/0/title"),
        "restore optional index and descendant dependencies");
  Check(
      compiled->Evaluate(absent, &optional_result).ok() && !optional_result.reads.contains("/form"),
      "optional dependencies replaced after null");
  for (const auto& source : {"theme.color.primaryDefault", " theme . color . primaryDefault ",
                             "(theme.color).primaryDefault", "theme['color']['primaryDefault']"}) {
    Check(CompiledExpression::Compile(source, &compiled).ok(), "compile static path");
    Check(compiled->StaticMemberPath() ==
              std::vector<std::string>{"theme", "color", "primaryDefault"},
          "AST static member path: " + std::string(source));
  }
  for (const auto& source :
       {"theme.color?.primaryDefault", "(theme?.color).primaryDefault", "theme.color[data.key]",
        "theme.color[concat('primary', 'Default')]", "theme.color.primaryDefault ?? '#000000'",
        "data.active ? theme.color.primaryDefault : theme.color.other"}) {
    Check(CompiledExpression::Compile(source, &compiled).ok(), "compile non-static path");
    Check(compiled->StaticMemberPath().empty(), "no static path: " + std::string(source));
  }
  std::cout << "PASS expression: " << checks << " checks\n";
}
