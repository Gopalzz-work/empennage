# A build of Empennage that checks the code and makes no library. check.cmake starts it.
# - clang-tidy checks each source file. check_file.cmake starts it and keeps the results.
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

# Downloads only the headers, unless the person has a local copy. The headers are in a folder that CI can keep.
# An imported target gives system headers. clang-tidy does not check them.
function(emp_add_headers target name repo folder)
  string(TOUPPER ${name} upper)
  if(NOT EMP_DEPS_DIR AND NOT FETCHCONTENT_SOURCE_DIR_${upper})
    set(commit ${EMP_PIN_${upper}})
    set(headers "${CMAKE_BINARY_DIR}/keep/headers")
    if(NOT EXISTS "${headers}/${name}-${commit}")
      set(archive "${CMAKE_BINARY_DIR}/${name}.tar.gz")
      file(DOWNLOAD https://github.com/${repo}/archive/${commit}.tar.gz "${archive}" STATUS status TLS_VERIFY ON)
      if(NOT status MATCHES "^0;")
        message(FATAL_ERROR "The download of ${repo} failed: ${status}")
      endif()
      file(REMOVE_RECURSE "${headers}/new")
      file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${headers}/new" PATTERNS "*.h")
      file(REMOVE "${archive}")
      file(GLOB new "${headers}/new/*")
      # Only a complete folder gets its last name. The folder of an old version is not necessary.
      file(GLOB old "${headers}/${name}-*")
      if(old)
        file(REMOVE_RECURSE ${old})
      endif()
      file(RENAME "${new}" "${headers}/${name}-${commit}")
      file(REMOVE_RECURSE "${headers}/new")
    endif()
    set(FETCHCONTENT_SOURCE_DIR_${upper} "${headers}/${name}-${commit}")
  endif()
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

set(keep "${CMAKE_BINARY_DIR}/keep")
file(MAKE_DIRECTORY "${keep}/passed")
cmake_path(ABSOLUTE_PATH emp_root NORMALIZE OUTPUT_VARIABLE repo)
set(CMAKE_C_COMPILER_LAUNCHER "${CMAKE_COMMAND}" -D CLANG_TIDY=${EMP_CLANG_TIDY} -D KEEP=${keep} -D ROOT=${repo}
  -P "${CMAKE_CURRENT_SOURCE_DIR}/check_file.cmake" --)
set(CMAKE_C_FLAGS_DEBUG "")
set(CMAKE_C_COMPILE_OBJECT
  "<CMAKE_C_COMPILER> <DEFINES> <INCLUDES> <FLAGS> -S -emit-llvm -o <OBJECT> <SOURCE>")
set(CMAKE_C_CREATE_STATIC_LIBRARY "\"${CMAKE_COMMAND}\" -E touch <TARGET>")
set(CMAKE_C_LINK_EXECUTABLE "\"${CMAKE_COMMAND}\" -E touch <TARGET>")
set(CMAKE_C_CREATE_SHARED_MODULE "\"${CMAKE_COMMAND}\" -E touch <TARGET>")
add_compile_options(-include "${CMAKE_CURRENT_SOURCE_DIR}/vk_result.h")
# A change of .clang-tidy, of a tool or of check_file.cmake changes the compile command. Ninja then checks all files again,
# and check_file.cmake does not use the old results.
execute_process(COMMAND "${EMP_CLANG_TIDY}" --version OUTPUT_VARIABLE tidy_version COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_C_COMPILER}" --version OUTPUT_VARIABLE clang_version COMMAND_ERROR_IS_FATAL ANY)
file(SHA256 "${emp_root}/.clang-tidy" tidy_settings)
file(SHA256 "${CMAKE_CURRENT_SOURCE_DIR}/check_file.cmake" check_file)
string(SHA256 tidy_settings "${tidy_settings} ${check_file} ${tidy_version} ${clang_version}")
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
