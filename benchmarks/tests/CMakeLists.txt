# These tests make no measurement, thus CI can run them. docs/benchmark.md describes the benchmark.
emp_add_test(benchmark_cases MODULE benchmark SOURCES test_cases.c LIBRARIES benchmark_parts)
emp_add_test(benchmark_report MODULE benchmark SOURCES test_report.c LIBRARIES benchmark_parts)
emp_add_test(benchmark_results MODULE benchmark SOURCES test_results.c LIBRARIES benchmark_parts)
emp_add_test(benchmark_scene
  MODULE benchmark
  SOURCES test_scene.c
  INTERNALS platform
  LIBRARIES benchmark_parts)
emp_add_test(benchmark_vulkan_timer
  VULKAN_ONLY
  MODULE benchmark
  SOURCES test_vulkan_timer.c
  LIBRARIES SDL3::SDL3 Vulkan::Headers)
add_dependencies(test_benchmark_vulkan_timer benchmark_vulkan_timer)
if(EMP_TEST_VULKAN)
  set_property(TEST benchmark_vulkan_timer_vulkan APPEND PROPERTY
    ENVIRONMENT "BENCHMARK_TEST_VULKAN_TIMER=$<TARGET_FILE:benchmark_vulkan_timer>")
endif()

add_test(NAME benchmark_memory_limit
  COMMAND ${CMAKE_COMMAND} -D PROGRAM=$<TARGET_FILE:empennage_memory> -P ${CMAKE_CURRENT_SOURCE_DIR}/check_memory_limit.cmake)
set_tests_properties(benchmark_memory_limit PROPERTIES
  LABELS benchmark TIMEOUT 180 ENVIRONMENT SDL_VIDEO_DRIVER=dummy)

add_test(NAME benchmark_program COMMAND empennage_benchmark --help)
set_tests_properties(benchmark_program PROPERTIES
  LABELS benchmark TIMEOUT 60 PASS_REGULAR_EXPRESSION "Measures Empennage and plain LVGL")
