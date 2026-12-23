emp_add_test(start_config MODULE start SOURCES test_config.c)
emp_add_test(start_stop MODULE start SOURCES test_start_stop.c)

if(TARGET vulkan_spy)
  emp_add_test(start_fallback MODULE start SOURCES test_fallback.c VULKAN_ONLY
    INTERNALS platform
    LIBRARIES SDL3::SDL3 Vulkan::Headers)
  emp_use_vulkan_spy(start_fallback)
endif()
