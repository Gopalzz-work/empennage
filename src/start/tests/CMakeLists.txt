emp_add_test(start_config MODULE start SOURCES test_config.c)
target_compile_definitions(test_start_config PRIVATE ${emp_renderer_definitions})
emp_add_test(start_log_calls NEEDS_SOFTWARE MODULE start SOURCES test_log_calls.c LIBRARIES SDL3::SDL3)
emp_add_test(start_stop NEEDS_SOFTWARE MODULE start SOURCES test_start_stop.c)

if(TARGET vulkan_spy)
  emp_add_test(start_fallback MODULE start SOURCES test_fallback.c ${PROJECT_SOURCE_DIR}/src/platform/tests/vulkan_spy_loader.c
    VULKAN_ONLY NEEDS_SOFTWARE
    INTERNALS platform
    LIBRARIES SDL3::SDL3 Vulkan::Headers)
  emp_use_vulkan_spy(start_fallback)
endif()
