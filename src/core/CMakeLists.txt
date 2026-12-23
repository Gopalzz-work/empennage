emp_add_module(core
  SOURCES
    emp_core.c
    emp_lvgl_memory.c
    emp_memory.c
  LIBRARIES lvgl::lvgl mimalloc-static)
