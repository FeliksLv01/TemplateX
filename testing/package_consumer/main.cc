#include "core/expression/expression_engine.h"
#ifndef EXPRESSION_ONLY
#include "core/document/document.h"
#endif

int main() {
  std::shared_ptr<const templatex::CompiledExpression> expression;
  if (!templatex::CompiledExpression::Compile("1 + 2", &expression).ok()) {
    return 1;
  }
  templatex::ExpressionResult result;
  if (!expression->Evaluate(templatex::Value(templatex::Value::Object{}), &result).ok()) {
    return 2;
  }
  const auto* number = std::get_if<double>(&result.value.storage());
  if (!number || *number != 3) {
    return 3;
  }
#ifndef EXPRESSION_ONLY
  templatex::TemplateDocument document;
  if (document.Load(R"({"template":{"root":{"id":"root","type":"View"}},"data":{}})") != "{}") {
    return 4;
  }
#endif
  return 0;
}
