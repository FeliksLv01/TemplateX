if(TEMPLATEX_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

# Object targets preserve module dependencies while producing self-contained
# distributable archives, matching GN's complete_static_lib behavior.
function(templatex_module name)
  add_library(${name} OBJECT ${ARGN})
  target_include_directories(${name} PRIVATE "${PROJECT_SOURCE_DIR}")
  target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic -fno-exceptions -fno-rtti)
  set_property(GLOBAL APPEND PROPERTY TEMPLATEX_OBJECT_TARGETS ${name})
endfunction()
