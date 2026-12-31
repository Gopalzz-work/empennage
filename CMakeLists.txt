cmake_minimum_required(VERSION 3.28)

# version.h is the only place that names the version.
file(STRINGS src/core/include/empennage/version.h version_lines REGEX "^#define EMP_VERSION_(MAJOR|MINOR|PATCH) [0-9]+$")
list(TRANSFORM version_lines REPLACE "^.* " "")
list(JOIN version_lines "." version)

project(empennage VERSION ${version} LANGUAGES C)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS src/core/include/empennage/version.h)

option(EMP_BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(EMP_BUILD_TESTKIT "Build the testkit, for the tests of an app. EMP_BUILD_TESTS also builds it" OFF)
option(EMP_BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
option(EMP_BUILD_BENCHMARKS "Build the benchmark" ${PROJECT_IS_TOP_LEVEL})
option(EMP_BUILD_DEVTOOLS "Build the devtools module" ${PROJECT_IS_TOP_LEVEL})
option(EMP_BUILD_MCP "Build the MCP server for coding agents. It needs EMP_BUILD_DEVTOOLS" ${PROJECT_IS_TOP_LEVEL})
option(EMP_WARNINGS_AS_ERRORS "Stop the build at a warning in Empennage code" ${PROJECT_IS_TOP_LEVEL})
option(EMP_TEST_VULKAN "Also run the tests on the Vulkan renderer. It needs a Vulkan 1.3 driver and the validation layers" OFF)
option(EMP_RENDERER_VULKAN "Build the Vulkan renderer" ON)
option(EMP_RENDERER_SOFTWARE "Build the software renderer of LVGL" ON)
set(EMP_FONT full CACHE STRING "The font in the library: full (Inter), latin (Inter with Latin characters only) or none")
set_property(CACHE EMP_FONT PROPERTY STRINGS full latin none)
option(EMP_BUILD_FUZZERS "Build the fuzz tests. It needs Clang and EMP_SANITIZE" OFF)
set(EMP_SANITIZE "" CACHE STRING "Sanitizers for GCC and Clang, for example address,undefined or thread")

if(NOT EMP_RENDERER_VULKAN AND NOT EMP_RENDERER_SOFTWARE)
  message(FATAL_ERROR "EMP_RENDERER_VULKAN and EMP_RENDERER_SOFTWARE are both off. Turn on one of them.")
endif()
if(EMP_TEST_VULKAN AND NOT EMP_RENDERER_VULKAN)
  message(FATAL_ERROR "EMP_TEST_VULKAN needs EMP_RENDERER_VULKAN.")
endif()

if(NOT EMP_FONT MATCHES "^(full|latin|none)$")
  message(FATAL_ERROR "EMP_FONT is \"${EMP_FONT}\". Use full, latin or none.")
endif()
if(EMP_BUILD_TESTS AND EMP_FONT STREQUAL "none")
  message(FATAL_ERROR "The tests of Empennage need Inter, thus EMP_FONT cannot be none. Turn off EMP_BUILD_TESTS.")
endif()

if(EMP_BUILD_TESTS)
  set(EMP_BUILD_TESTKIT ON)
  if(NOT EMP_RENDERER_SOFTWARE)
    set(EMP_TEST_VULKAN ON) # The tests have no other renderer.
  endif()
endif()

# The start module and the tests see the options with these names, because core.h has values with the names of the options.
set(emp_renderer_definitions
  EMP_HAS_VULKAN=$<BOOL:${EMP_RENDERER_VULKAN}> EMP_HAS_SOFTWARE=$<BOOL:${EMP_RENDERER_SOFTWARE}>)

include(cmake/EmpCompiler.cmake)
include(cmake/EmpDependencies.cmake)
include(cmake/EmpModule.cmake)

if(PROJECT_IS_TOP_LEVEL AND CMAKE_GENERATOR MATCHES "Visual Studio")
  add_compile_options(/MP6) # Without this option, Visual Studio compiles the files of a library one by one.
endif()
emp_enable_sanitizers()
emp_add_dependencies()

# The modules add their sources, headers and libraries to this target. Do not add module sources here.
add_library(empennage STATIC)
add_library(empennage::empennage ALIAS empennage)
set_target_properties(empennage PROPERTIES LINKER_LANGUAGE C)
target_link_libraries(empennage PUBLIC lvgl::lvgl)
if(MSVC)
  # An incremental link keeps data of the old library in an .ilk file. After a change of the library, link.exe then
  # sometimes stops with LNK1235 or LNK1236, although the library is correct. An app has the same problem.
  target_link_options(empennage INTERFACE /INCREMENTAL:NO)
else()
  # The linker removes unused functions. With MSVC, a release build does this without an option.
  target_link_options(empennage INTERFACE LINKER:--gc-sections)
endif()

# A module comes after the modules that it depends on.
set(emp_modules core platform text draw style theme component start)
if(EMP_RENDERER_VULKAN)
  list(INSERT emp_modules 2 gpu)
endif()
if(EMP_BUILD_DEVTOOLS)
  list(APPEND emp_modules devtools)
endif()
if(EMP_BUILD_MCP)
  if(NOT EMP_BUILD_DEVTOOLS)
    message(FATAL_ERROR "EMP_BUILD_MCP needs EMP_BUILD_DEVTOOLS.")
  endif()
  list(APPEND emp_modules mcp)
endif()
if(EMP_BUILD_TESTKIT)
  list(APPEND emp_modules testkit)
endif()

foreach(module IN LISTS emp_modules)
  add_subdirectory(src/${module})
endforeach()

if(EMP_BUILD_TESTS)
  enable_testing()
  foreach(module IN LISTS emp_modules)
    add_subdirectory(src/${module}/tests)
  endforeach()
  add_subdirectory(tests)
endif()

if(EMP_BUILD_FUZZERS)
  enable_testing()
  add_subdirectory(tests/fuzz)
endif()

if(EMP_BUILD_EXAMPLES)
  enable_testing()
  add_subdirectory(examples)
endif()

if(EMP_BUILD_BENCHMARKS)
  enable_testing()
  add_subdirectory(benchmarks)
endif()
