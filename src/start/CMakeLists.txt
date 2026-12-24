# Puts the modules together. It has emp_start, emp_stop and the header empennage.h.
emp_add_module(start
  SOURCES
    emp_start.c
  DEPENDS core platform text gpu draw style theme component
  LIBRARIES lvgl::lvgl Vulkan::Headers)
