if(NOT EMSCRIPTEN)
  templatex_module(templatex_threading task_runner.cc)
  target_link_libraries(templatex_threading PRIVATE Threads::Threads)
endif()
