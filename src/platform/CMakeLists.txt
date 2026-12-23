emp_add_module(platform
  SOURCES
    emp_clipboard.c
    emp_input.c
    emp_platform.c
    emp_post.c
    emp_software_driver.c
    emp_vulkan_surface.c
    emp_window.c
  DEPENDS core
  LIBRARIES lvgl::lvgl SDL3::SDL3)
