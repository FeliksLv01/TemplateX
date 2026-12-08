cmake_minimum_required(VERSION 3.24)
project(TemplateX VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

option(TEMPLATEX_ENABLE_YOGA "Build the native layout backend" ON)
option(TEMPLATEX_BUILD_TESTS "Build host regression tests" ON)
option(TEMPLATEX_BUILD_EXAMPLES "Build the layout command-line example" ON)
option(TEMPLATEX_BUILD_SHARED "Build the C ABI shared library" ON)
option(TEMPLATEX_SANITIZE "Enable address and undefined behavior sanitizers" OFF)
if(EMSCRIPTEN)
  set(TEMPLATEX_ENABLE_YOGA OFF CACHE BOOL "Build the native layout backend" FORCE)
  set(TEMPLATEX_BUILD_SHARED OFF CACHE BOOL "Build the C ABI shared library" FORCE)
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_custom_target(check_component_properties
  COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/generate_component_properties.py --check --native-check
  WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
  COMMENT "Checking generated platform component properties")
find_package(Threads REQUIRED)
include(cmake/TemplateXCompilerOptions.cmake)
add_subdirectory(third_party/rapidjson)
if(TEMPLATEX_ENABLE_YOGA)
  add_subdirectory(third_party/yoga)
endif()
add_subdirectory(core)
add_subdirectory(platform)

get_property(core_objects GLOBAL PROPERTY TEMPLATEX_OBJECT_TARGETS)
add_library(templatex_static STATIC)
add_dependencies(templatex_static check_component_properties)
foreach(module IN LISTS core_objects)
  target_sources(templatex_static PRIVATE $<TARGET_OBJECTS:${module}>)
endforeach()
set_target_properties(templatex_static PROPERTIES OUTPUT_NAME TemplateX EXPORT_NAME Core)
add_library(TemplateX::Core ALIAS templatex_static)
target_link_libraries(templatex_static PUBLIC Threads::Threads)
if(ANDROID AND TEMPLATEX_ENABLE_YOGA)
  target_link_libraries(templatex_static PUBLIC log)
endif()
target_compile_features(templatex_static PUBLIC cxx_std_20)
target_include_directories(templatex_static PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:include>)
if(NOT TEMPLATEX_ENABLE_YOGA)
  target_compile_definitions(templatex_static PUBLIC TEMPLATEX_NO_YOGA=1)
endif()

add_library(templatex_expression_static STATIC
  $<TARGET_OBJECTS:templatex_base>
  $<TARGET_OBJECTS:templatex_expression>)
set_target_properties(templatex_expression_static PROPERTIES OUTPUT_NAME TemplateXExpression EXPORT_NAME Expression)
add_library(TemplateX::Expression ALIAS templatex_expression_static)
target_link_libraries(templatex_expression_static PUBLIC Threads::Threads)
target_compile_features(templatex_expression_static PUBLIC cxx_std_20)
target_include_directories(templatex_expression_static PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}> $<INSTALL_INTERFACE:include>)

if(TEMPLATEX_BUILD_SHARED AND TEMPLATEX_ENABLE_YOGA)
  add_library(templatex_shared SHARED)
  foreach(module IN LISTS core_objects)
    if(NOT module STREQUAL "templatex_apple")
      target_sources(templatex_shared PRIVATE $<TARGET_OBJECTS:${module}>)
    endif()
  endforeach()
  target_link_libraries(templatex_shared PRIVATE Threads::Threads)
  if(ANDROID)
    target_link_libraries(templatex_shared PRIVATE log)
  endif()
  set_target_properties(templatex_shared PROPERTIES OUTPUT_NAME TemplateX)
endif()

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
install(TARGETS templatex_static templatex_expression_static EXPORT TemplateXTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY core/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/core
  FILES_MATCHING PATTERN "*.h" PATTERN "yoga" EXCLUDE
  PATTERN "layout_snapshot_json.h" EXCLUDE
  PATTERN "expression_internal.h" EXCLUDE PATTERN "template_assembler_internal.h" EXCLUDE)
install(FILES core/component/generated_component_types.inc
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/core/component)
install(FILES platform/common/templatex_c_api.h platform/common/templatex_export.h platform/common/templatex_logging.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/platform/common)
install(EXPORT TemplateXTargets NAMESPACE TemplateX:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/TemplateX)
configure_package_config_file(cmake/TemplateXConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/TemplateXConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/TemplateX)
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/TemplateXConfigVersion.cmake
  COMPATIBILITY SameMajorVersion)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/TemplateXConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/TemplateXConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/TemplateX)
if(TEMPLATEX_BUILD_TESTS)
  enable_testing()
  add_subdirectory(testing)
endif()
if(TEMPLATEX_BUILD_EXAMPLES AND TEMPLATEX_ENABLE_YOGA)
  add_subdirectory(examples)
endif()

if(NOT CMAKE_CROSSCOMPILING)
  add_executable(templatex_compiler tools/compiler/main.cc)
  target_link_libraries(templatex_compiler PRIVATE TemplateX::Core)
endif()
