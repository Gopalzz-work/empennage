# A build of Empennage that checks the code and makes no library. check.cmake starts it.
# - clang-tidy checks each source file.
# - The object files are LLVM text. check.cmake finds recursion in them.
# - The dependencies supply only their headers. Thus the build is fast and needs no system packages.

cmake_minimum_required(VERSION 3.28)

set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
project(empennage_code_rules LANGUAGES C)

if(NOT CMAKE_C_COMPILER_ID STREQUAL "Clang")
  message(FATAL_ERROR "The code rule checks need Clang. Use tools/code-rules/check.cmake.")
endif()

set(emp_root "${CMAKE_CURRENT_SOURCE_DIR}/../..")
include(${emp_root}/cmake/EmpDependencies.cmake)
include(${emp_root}/cmake/EmpCompiler.cmake)

# An imported target gives system headers. clang-tidy does not check them.
function(emp_add_headers target name repo folder)
  emp_fetch(${name} ${repo} SOURCE_SUBDIR this-folder-does-not-exist)
  FetchContent_GetProperties(${name} SOURCE_DIR source_dir)
  add_library(${target} INTERFACE IMPORTED GLOBAL)
  target_include_directories(${target} INTERFACE "${source_dir}/${folder}")
endfunction()

emp_add_headers(lvgl::lvgl lvgl lvgl/lvgl .)
target_include_directories(lvgl::lvgl INTERFACE "${emp_root}/config")
target_compile_definitions(lvgl::lvgl INTERFACE LV_CONF_INCLUDE_SIMPLE)
emp_add_headers(SDL3::SDL3 sdl3 libsdl-org/SDL include)
emp_add_headers(Freetype::Freetype freetype freetype/freetype include)
emp_add_headers(mimalloc-static mimalloc microsoft/mimalloc include)
emp_add_headers(Vulkan::Headers vulkan_headers KhronosGroup/Vulkan-Headers include)

set(CMAKE_C_CLANG_TIDY "${EMP_CLANG_TIDY}" --quiet --header-filter=.*)
set(CMAKE_C_FLAGS_DEBUG "")
set(CMAKE_C_COMPILE_OBJECT
  "<CMAKE_C_COMPILER> <DEFINES> <INCLUDES> <FLAGS> -S -emit-llvm -o <OBJECT> <SOURCE>")
set(CMAKE_C_CREATE_STATIC_LIBRARY "\"${CMAKE_COMMAND}\" -E touch <TARGET>")
set(CMAKE_C_LINK_EXECUTABLE "\"${CMAKE_COMMAND}\" -E touch <TARGET>")
set(CMAKE_C_CREATE_SHARED_MODULE "\"${CMAKE_COMMAND}\" -E touch <TARGET>")
add_compile_options(-include "${CMAKE_CURRENT_SOURCE_DIR}/vk_result.h")
# A change of .clang-tidy changes the compile command, and Ninja then checks all files again.
file(SHA256 "${emp_root}/.clang-tidy" tidy_settings)
add_compile_definitions(EMP_TIDY_SETTINGS=${tidy_settings})
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${emp_root}/.clang-tidy")

set(EMP_BUILD_TESTS ON)
set(EMP_BUILD_EXAMPLES ON)
set(EMP_BUILD_BENCHMARKS ON)
set(EMP_BUILD_DEVTOOLS ON)
set(EMP_BUILD_MCP ON)
set(EMP_WARNINGS_AS_ERRORS ON)
add_subdirectory(${emp_root} empennage)

# Each folder in examples/ is one target. check.cmake expects an error from each bad one.
file(GLOB examples RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" CONFIGURE_DEPENDS examples/*)
foreach(example IN LISTS examples)
  file(GLOB_RECURSE sources CONFIGURE_DEPENDS "${example}/*.c")
  cmake_path(GET example FILENAME name)
  add_library(example_${name} OBJECT EXCLUDE_FROM_ALL ${sources})
  emp_target_defaults(example_${name})
  target_link_libraries(example_${name} PRIVATE lvgl::lvgl Vulkan::Headers)
endforeach()
