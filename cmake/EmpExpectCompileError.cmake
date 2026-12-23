# Builds one target. The compiler must report the line of SOURCE that has the comment "expect an error".
# emp_add_compile_error_test in EmpModule.cmake starts this script.

cmake_minimum_required(VERSION 3.28)

file(READ "${SOURCE}" text)
string(FIND "${text}" "/* expect an error */" position)
if(position EQUAL -1)
  message(FATAL_ERROR "${SOURCE} has no line with the comment: expect an error")
endif()
string(SUBSTRING "${text}" 0 ${position} text)
string(REGEX MATCHALL "\n" line_ends "${text}")
list(LENGTH line_ends line)
math(EXPR line "${line} + 1")

set(options "")
if(GENERATOR MATCHES "Visual Studio")
  # The dependencies are up to date. Without this option, Visual Studio examines each of them again.
  set(options -- /p:BuildProjectReferences=false)
endif()
execute_process(
  COMMAND "${CMAKE_COMMAND}" --build "${BUILD_DIR}" --target "${TARGET}" --config "${CONFIG}" ${options}
  RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE output)
if(result EQUAL 0)
  message(FATAL_ERROR "The compiler accepted line ${line} of ${SOURCE}.")
endif()

# GCC and Clang write "file.c:7:", and MSVC writes "file.c(7".
cmake_path(GET SOURCE FILENAME name)
if(NOT output MATCHES "${name}[:(]${line}[^0-9]")
  message(FATAL_ERROR "The build failed, but not because of line ${line} of ${SOURCE}.\n${output}")
endif()
