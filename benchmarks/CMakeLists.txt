# The benchmark. docs/benchmark.md describes how to use it.

if(NOT EMP_RENDERER_VULKAN OR NOT EMP_RENDERER_SOFTWARE)
  message(STATUS "The benchmark needs both renderers, thus this build does not have it.")
  return()
endif()

if(EMP_FONT STREQUAL "none")
  message(STATUS "The benchmark needs Inter, thus this build does not have it.")
  return()
endif()

if(WIN32)
  set(computer computer_win32.c)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(computer computer_linux.c)
else()
  message(STATUS "The benchmark supports only Windows and Linux.")
  return()
endif()

# The program and its tests use these sources.
add_library(benchmark_parts OBJECT
  cases.c ${computer} report.c results.c scene.c scene_empennage.c scene_lvgl.c startup.c)
emp_target_defaults(benchmark_parts)
target_include_directories(benchmark_parts PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(benchmark_parts PUBLIC
  empennage::empennage empennage::platform_headers empennage::text_headers SDL3::SDL3 Vulkan::Headers
  $<$<BOOL:${WIN32}>:advapi32> $<$<BOOL:${WIN32}>:psapi> $<$<NOT:$<BOOL:${WIN32}>>:m>)
if(UNIX)
  target_compile_definitions(benchmark_parts PRIVATE _POSIX_C_SOURCE=200809L) # for clock_gettime
endif()

# A Vulkan library that measures the renderer. The program loads it while it runs.
add_library(benchmark_vulkan_timer MODULE vulkan_timer.c)
emp_target_defaults(benchmark_vulkan_timer)
target_link_libraries(benchmark_vulkan_timer PRIVATE Vulkan::Headers ${CMAKE_DL_LIBS})
if(MSVC)
  target_link_options(benchmark_vulkan_timer PRIVATE /EXPORT:vkGetInstanceProcAddr /EXPORT:benchmark_vulkan_timer)
endif()

add_executable(empennage_benchmark main.c app.c)
emp_target_defaults(empennage_benchmark)
target_link_libraries(empennage_benchmark PRIVATE benchmark_parts)
add_dependencies(empennage_benchmark benchmark_vulkan_timer)
target_compile_definitions(empennage_benchmark PRIVATE
  BENCHMARK_VULKAN_TIMER="$<TARGET_FILE_NAME:benchmark_vulkan_timer>"
  BENCHMARK_VERSION="${PROJECT_VERSION}"
  BENCHMARK_BUILD="${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}, $<CONFIG>")

add_executable(empennage_memory memory.c)
emp_target_defaults(empennage_memory)
target_link_libraries(empennage_memory PRIVATE benchmark_parts empennage::gpu_headers)

if(EMP_BUILD_TESTS)
  add_subdirectory(tests)
endif()
