#include "core/expression/expression_engine.h"
#ifndef EXPRESSION_ONLY
#include "core/renderer/template_assembler.h"
#include "platform/common/templatex_logging.h"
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
  templatex::TemplateAssembler instance;
  if (instance.UpdateTheme(R"({"color":{},"font":{}})") != "{}") {
    return 8;
  }
  if (instance.Load(R"({"template":{"root":{"id":"root","type":"View"}},"data":{}})") != "{}") {
    return 4;
  }
  int errors = 0;
  if (!TemplateXSetLogCallback(
          &errors,
          [](void* context, int level, const char*, size_t length) {
            if (level == TemplateXLogError && length) {
              ++*static_cast<int*>(context);
            }
          },
          nullptr)) {
    return 5;
  }
  const bool rejected = instance.Load("{") != "{}";
  if (!TemplateXSetLogCallback(nullptr, nullptr, nullptr)) {
    return 6;
  }
  if (!rejected || errors != 1) {
    return 7;
  }
#endif
  return 0;
}
