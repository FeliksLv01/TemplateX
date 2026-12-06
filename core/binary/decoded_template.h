#pragma once
#include <rapidjson/document.h>

#include <map>

#include "core/binary/binary_template.h"
#include "core/expression/expression_engine.h"

namespace templatex {
struct DecodedTemplate {
  templatex_rapidjson::Document definition;
  std::map<std::string, std::shared_ptr<const CompiledExpression>> expressions;
};
// Definition strings borrow bytes. The assembler retains their immutable owner.
Status DecodeTemplate(std::string_view bytes, DecodedTemplate* output);
}  // namespace templatex
