add_executable(templatex_wasm dom_wasm_api.cc)
target_link_libraries(templatex_wasm PRIVATE templatex_static)
add_executable(templatex_expression_wasm expression_wasm_api.cc)
target_link_libraries(templatex_expression_wasm PRIVATE templatex_expression_static templatex_rapidjson)
foreach(target templatex_wasm templatex_expression_wasm)
  set_target_properties(${target} PROPERTIES SUFFIX ".js")
  target_compile_options(${target} PRIVATE -fexceptions)
  target_link_options(${target} PRIVATE -fexceptions --no-entry
    -sSTACK_SIZE=4194304 -sMODULARIZE=1 -sEXPORT_ES6=1
    -sALLOW_MEMORY_GROWTH=1 -sENVIRONMENT=web,node
    "-sEXPORTED_RUNTIME_METHODS=cwrap,UTF8ToString")
endforeach()
