# A Vulkan library for test_old_device. The test loads it while it runs.
add_library(old_vulkan MODULE old_vulkan.c)
emp_target_defaults(old_vulkan)
target_link_libraries(old_vulkan PRIVATE Vulkan::Headers)
if(MSVC)
  target_link_options(old_vulkan PRIVATE /EXPORT:vkGetInstanceProcAddr) # The other linkers export all functions.
endif()

emp_add_test(gpu_heap MODULE gpu SOURCES test_heap.c INTERNALS gpu LIBRARIES Vulkan::Headers)
emp_add_test(gpu_memory_types MODULE gpu SOURCES test_memory_types.c
  INTERNALS gpu
  LIBRARIES lvgl::lvgl Vulkan::Headers)
emp_add_test(gpu_device_report MODULE gpu SOURCES test_device_report.c VULKAN_ONLY)
emp_add_test(gpu_validation MODULE gpu SOURCES test_validation.c VULKAN_ONLY
  INTERNALS gpu
  LIBRARIES SDL3::SDL3 Vulkan::Headers)
emp_add_test(gpu_texture MODULE gpu SOURCES test_texture.c VULKAN_ONLY
  INTERNALS gpu
  LIBRARIES Vulkan::Headers)
emp_add_test(gpu_memory MODULE gpu SOURCES test_gpu_memory.c VULKAN_ONLY
  INTERNALS gpu
  LIBRARIES Vulkan::Headers)
if(TARGET vulkan_spy)
  emp_add_test(gpu_pipeline_cache MODULE gpu SOURCES test_pipeline_cache.c ${PROJECT_SOURCE_DIR}/src/platform/tests/vulkan_spy_loader.c
    VULKAN_ONLY
    LIBRARIES SDL3::SDL3 Vulkan::Headers)
  emp_use_vulkan_spy(gpu_pipeline_cache)
endif()
emp_add_test(gpu_leak MODULE gpu SOURCES test_leak.c VULKAN_ONLY
  INTERNALS core gpu
  LIBRARIES Vulkan::Headers)
if(EMP_TEST_VULKAN)
  # The driver does not release the memory of the image that this test does not destroy.
  set_property(TEST gpu_leak_vulkan APPEND PROPERTY ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")
endif()
emp_add_test(gpu_old_device MODULE gpu SOURCES test_old_device.c LIBRARIES SDL3::SDL3)
add_dependencies(test_gpu_old_device old_vulkan)
set_property(TEST gpu_old_device APPEND PROPERTY ENVIRONMENT "EMP_TEST_OLD_VULKAN=$<TARGET_FILE:old_vulkan>")
