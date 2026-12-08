#ifndef TEMPLATEX_CORE_BINARY_DECODED_TEMPLATE_H_
#define TEMPLATEX_CORE_BINARY_DECODED_TEMPLATE_H_

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "core/binary/binary_template.h"
#include "core/expression/expression_engine.h"

namespace templatex {
struct ExprRef {
  uint32_t index;
};

struct IRValue {
  using Array = std::vector<IRValue>;
  using Object = std::vector<std::pair<std::string, IRValue>>;
  std::variant<Value, ExprRef, Array, Object> data;

  // At ingestion, unescape literal strings and fold fully static containers.
  void PrepareBinding();

  const Value* literal() const { return std::get_if<Value>(&data); }
  const ExprRef* expression() const { return std::get_if<ExprRef>(&data); }
};

struct IRAction {
  std::variant<std::string, ExprRef> type;
  std::optional<IRValue> when;
  std::optional<IRValue> params;
};

struct IRListener {
  std::optional<IRValue> params;
  std::optional<std::vector<IRAction>> actions;
  bool stop = false;
};

struct IREvent {
  IRListener target;
  std::optional<IRListener> capture;
  std::string error;
};

struct IRCell {
  std::string component;
  IRValue::Object props;
  std::string error;
  // Row metadata uses the component name before the window needs its parameters.
  bool valid_props = true;
};

struct IRNode {
  std::string id;
  std::string type_name;
  std::optional<std::string> component;
  IRValue::Object props;
  IRValue::Object style;
  std::vector<std::pair<std::string, IREvent>> events;
  std::optional<std::vector<IRNode>> children;
  std::unique_ptr<IRNode> template_node;
  using Cells = std::map<std::string, IRCell, std::less<>>;
  std::optional<Cells> cells;
  // A dormant cell or unused component is validated when first materialized.
  std::string error;
};

struct IRComponent {
  std::vector<std::pair<std::string, std::string>> props;
  IRNode root;
  std::string schema_error;
};

using IRComponents = std::map<std::string, IRComponent, std::less<>>;

struct ThemeReference {
  std::vector<std::string> keys;
  std::string path;
};

std::string EscapePointerSegment(std::string_view key);

struct ExpressionTable {
  void Add(std::shared_ptr<const CompiledExpression> expression);
  std::vector<std::shared_ptr<const CompiledExpression>> expressions;
  std::vector<ThemeReference> theme_references;
  mutable size_t evaluations = 0;
};

struct DecodedTemplate {
  IRNode root;
  std::optional<IRComponents> components;
  ExpressionTable bindings;
};

Status DecodeTemplate(std::string_view bytes, DecodedTemplate* output);
}  // namespace templatex

#endif  // TEMPLATEX_CORE_BINARY_DECODED_TEMPLATE_H_
