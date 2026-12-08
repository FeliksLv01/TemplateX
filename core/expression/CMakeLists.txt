templatex_module(templatex_expression
  expression_engine.cc
  expression_lexer.cc
  expression_parser.cc
  expression_ast.cc
  expression_evaluator.cc
)
target_link_libraries(templatex_expression PRIVATE templatex_base templatex_value)
target_compile_options(templatex_expression PRIVATE -fexceptions)
