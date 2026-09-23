find_package(Java 17 REQUIRED COMPONENTS Runtime)
set(parser_dir "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(parser_files
  "${parser_dir}/HiExpressionLexer.cpp" "${parser_dir}/HiExpressionLexer.h"
  "${parser_dir}/HiExpressionParser.cpp" "${parser_dir}/HiExpressionParser.h")
add_custom_command(OUTPUT ${parser_files}
  COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/generate_expression.py"
    --java "${Java_JAVA_EXECUTABLE}"
    --grammar "${CMAKE_CURRENT_SOURCE_DIR}/HiExpression.g4"
    --jar "${PROJECT_SOURCE_DIR}/third_party/antlr4/tool/antlr-4.13.2-complete.jar"
    --out "${parser_dir}"
  DEPENDS HiExpression.g4 "${PROJECT_SOURCE_DIR}/tools/generate_expression.py"
    "${PROJECT_SOURCE_DIR}/third_party/antlr4/tool/antlr-4.13.2-complete.jar"
  VERBATIM)
templatex_module(templatex_expression expression_engine.cc ${parser_files})
target_include_directories(templatex_expression PRIVATE "${parser_dir}")
target_link_libraries(templatex_expression PRIVATE templatex_antlr4 templatex_rapidjson templatex_base templatex_value)
target_compile_options(templatex_expression PRIVATE -fexceptions -frtti)
