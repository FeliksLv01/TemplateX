templatex_module(templatex_binary binary_template.cc decoded_template.cc template_cache.cc)
target_link_libraries(templatex_binary PRIVATE templatex_value templatex_expression templatex_component templatex_base templatex_rapidjson)
target_compile_options(templatex_binary PRIVATE -fexceptions)
set(model "${PROJECT_SOURCE_DIR}/catalog/generated-type-model.json")
set(policy "${PROJECT_SOURCE_DIR}/tools/codegen/runtime_policy.py")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${model}" "${policy}")
file(SHA256 "${model}" model_digest)
# Moving and renaming native outputs changed codegen metadata without changing the wire schema.
# Preserve the existing TXB1 wire ID for these exact, schema-equivalent manifests.
if(model_digest STREQUAL "6a821c73eafb87b8ceafc7f35f4dc6835f3b2ddfe31081def6a2da4ea96d28bb" OR
   model_digest STREQUAL "eabaa56dabfb00fe2a1513638b9818268e152f578c096c46a589f82055407e4d")
  set(catalog_hash "7b0bfd02")
else()
  string(SUBSTRING "${model_digest}" 0 8 catalog_hash)
endif()
target_compile_definitions(templatex_binary PRIVATE TX_CATALOG_HASH=0x${catalog_hash}u)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/binary_defaults.inc" "${CMAKE_CURRENT_BINARY_DIR}/binary_value_defaults.inc"
  COMMAND ${Python3_EXECUTABLE} -B "${CMAKE_CURRENT_SOURCE_DIR}/defaults.py" "${policy}" "${CMAKE_CURRENT_BINARY_DIR}/binary_defaults.inc" "${CMAKE_CURRENT_BINARY_DIR}/binary_value_defaults.inc"
  DEPENDS defaults.py "${policy}" VERBATIM)
target_sources(templatex_binary PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/binary_defaults.inc" "${CMAKE_CURRENT_BINARY_DIR}/binary_value_defaults.inc")
target_include_directories(templatex_binary PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
