add_library(templatex_jni SHARED jni.cc)
target_link_libraries(templatex_jni PRIVATE templatex_static)
target_compile_options(templatex_jni PRIVATE -Wall -Wextra -fno-exceptions -fno-rtti)
