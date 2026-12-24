# Compares the size of a program with its limit in limits.cmake.
#   cmake -D NAME=windows-msvc -D PROGRAM=build/example/Release/hello.exe -P tools/size/check.cmake
#
# On Linux, set STRIP to the program strip. The check then measures a copy without the symbols. A program with MSVC has its
# symbols in a different file.

cmake_minimum_required(VERSION 3.28)

foreach(variable IN ITEMS NAME PROGRAM)
  if(NOT DEFINED ${variable})
    message(FATAL_ERROR "Set ${variable}. The first lines of this file have an example.")
  endif()
endforeach()
if(NOT EXISTS "${PROGRAM}")
  message(FATAL_ERROR "The program ${PROGRAM} does not exist.")
endif()

if(NOT DEFINED LIMIT)
  include("${CMAKE_CURRENT_LIST_DIR}/limits.cmake")
  if(NOT DEFINED EMP_SIZE_LIMIT_${NAME})
    message(FATAL_ERROR "limits.cmake has no limit for ${NAME}.")
  endif()
  set(LIMIT "${EMP_SIZE_LIMIT_${NAME}}")
endif()

set(measured "${PROGRAM}")
if(STRIP)
  set(measured "${PROGRAM}.stripped")
  execute_process(COMMAND "${STRIP}" -o "${measured}" "${PROGRAM}" COMMAND_ERROR_IS_FATAL ANY)
endif()
file(SIZE "${measured}" size)
if(STRIP)
  file(REMOVE "${measured}")
endif()

message(STATUS "${NAME}: ${size} bytes, limit ${LIMIT} bytes")
if(size GREATER LIMIT)
  math(EXPR above "${size} - ${LIMIT}")
  message(FATAL_ERROR "The program is ${above} bytes too large. Find the cause, or change the limit in tools/size/limits.cmake "
    "and give the reason in the commit.")
endif()
