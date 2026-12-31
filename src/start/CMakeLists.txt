# Puts the modules together. It has emp_start, emp_stop and the header empennage.h.
emp_add_module(start
  SOURCES
    emp_start.c
  DEPENDS core platform text draw style theme component
  LIBRARIES lvgl::lvgl)
target_compile_definitions(empennage_start PRIVATE ${emp_renderer_definitions})
