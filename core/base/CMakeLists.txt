templatex_module(templatex_base status.cc logging.cc)
set_source_files_properties(logging.cc PROPERTIES COMPILE_OPTIONS -fexceptions)
add_subdirectory(threading)
