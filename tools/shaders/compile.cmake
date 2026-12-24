# Compiles the shaders of all modules to C data. The C data is in the repo, thus a build of Empennage needs no shader
# compiler. docs/build.md describes when to run this script.
#
#   cmake -P tools/shaders/compile.cmake               writes the C data
#   cmake -D CHECK=ON -P tools/shaders/compile.cmake   fails if the C data in the repo is not equal to the result
#
# Each src/<module>/shaders/<name>.<stage> gives src/<module>/shaders/generated/<name>_<stage>.h. The shaders of the tests
# are in src/<module>/tests/shaders. Set GLSLC to the path of the compiler if it is not in PATH and not in the folder of
# the VULKAN_SDK variable.

cmake_minimum_required(VERSION 3.28)

# A different version gives different C data. The version is that of glslc in this Vulkan SDK.
set(sdk_version 1.4.370.0)
set(glslc_version "shaderc v2026.5-rc1 v2026.4-24-ga990be0")
set(flags --target-env=vulkan1.3 -O -Werror -mfmt=c)

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH repo) # tools
cmake_path(GET repo PARENT_PATH repo)
set(work_folder "${repo}/build/shaders")

find_program(GLSLC glslc HINTS "$ENV{VULKAN_SDK}/bin")
if(NOT GLSLC)
  message(FATAL_ERROR "glslc is missing. Install the Vulkan SDK ${sdk_version}.")
endif()
execute_process(COMMAND "${GLSLC}" --version OUTPUT_VARIABLE version COMMAND_ERROR_IS_FATAL ANY)
string(REGEX MATCH "^[^\r\n]*" version "${version}")
if(NOT version STREQUAL glslc_version)
  message(FATAL_ERROR "${GLSLC} is '${version}'. Use '${glslc_version}' from the Vulkan SDK ${sdk_version}.")
endif()

# Compiles one shader and writes its C code to the variable <result>.
function(compile_shader shader array result)
  cmake_path(GET shader FILENAME file_name)
  set(data_file "${work_folder}/${array}.txt")
  execute_process(COMMAND "${GLSLC}" ${flags} -o "${data_file}" "${shader}" COMMAND_ERROR_IS_FATAL ANY)
  file(READ "${data_file}" data)
  string(REPLACE "\r" "" data "${data}")
  string(STRIP "${data}" data)
  set(${result} "/* tools/shaders/compile.cmake made this file from ${file_name}. Do not edit it. */

#include <stdint.h>

static const uint32_t ${array}[] = ${data};
" PARENT_SCOPE)
endfunction()

file(MAKE_DIRECTORY "${work_folder}")
file(GLOB shaders LIST_DIRECTORIES false "${repo}/src/*/shaders/*.vert" "${repo}/src/*/shaders/*.frag"
  "${repo}/src/*/tests/shaders/*.vert" "${repo}/src/*/tests/shaders/*.frag")
file(GLOB old_files LIST_DIRECTORIES false "${repo}/src/*/shaders/generated/*"
  "${repo}/src/*/tests/shaders/generated/*")
if(NOT shaders)
  message(FATAL_ERROR "There are no shaders in ${repo}/src.")
endif()

set(problems "")
foreach(shader IN LISTS shaders)
  cmake_path(GET shader PARENT_PATH folder)
  cmake_path(GET shader FILENAME file_name)
  string(REPLACE "." "_" array "${file_name}")
  set(c_file "${folder}/generated/${array}.h")
  compile_shader("${shader}" ${array} code)
  list(REMOVE_ITEM old_files "${c_file}")
  set(old_code "")
  if(EXISTS "${c_file}")
    file(READ "${c_file}" old_code)
  endif()
  if(old_code STREQUAL code)
    continue()
  endif()
  if(CHECK)
    list(APPEND problems "${c_file} is not equal to the result of ${file_name}")
  else()
    file(CONFIGURE OUTPUT "${c_file}" CONTENT "${code}" @ONLY NEWLINE_STYLE LF)
    message(STATUS "Changed: ${c_file}")
  endif()
endforeach()

foreach(old_file IN LISTS old_files)
  if(CHECK)
    list(APPEND problems "${old_file} has no shader")
  else()
    file(REMOVE "${old_file}")
    message(STATUS "Removed: ${old_file}")
  endif()
endforeach()

if(problems)
  list(JOIN problems "\n  " text)
  message(FATAL_ERROR "The shaders and their C data are different. Run cmake -P tools/shaders/compile.cmake.\n  ${text}")
endif()
list(LENGTH shaders count)
message(STATUS "${count} shaders are up to date.")
