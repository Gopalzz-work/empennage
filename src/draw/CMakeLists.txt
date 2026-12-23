emp_add_module(draw
  SOURCES
    emp_vulkan_driver.c
  DEPENDS core platform gpu text
  LIBRARIES lvgl::lvgl Vulkan::Headers)
