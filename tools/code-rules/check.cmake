# Checks the code rules that a tool can detect. docs/code-rules.md describes them.
#   cmake -P tools/code-rules/check.cmake
# First the bad examples must fail, then the code of the repo must pass.

cmake_minimum_required(VERSION 3.28)

cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH root)
cmake_path(GET root PARENT_PATH root)
set(build "${root}/build/code-rules")
set(examples "${CMAKE_CURRENT_LIST_DIR}/examples")

# --- Checks. Each one appends its errors to the list `errors` of the caller.

# Reports goto. The tokens of Clang show it also in code that this system does not compile.
function(check_goto folder files)
  foreach(file IN LISTS files)
    file(STRINGS "${folder}/${file}" candidates REGEX "goto" LIMIT_COUNT 1)
    if(candidates STREQUAL "")
      continue()
    endif()
    execute_process(
      COMMAND "${EMP_CLANG}" -fsyntax-only -Xclang -dump-raw-tokens -x c "${file}"
      WORKING_DIRECTORY "${folder}"
      OUTPUT_VARIABLE tokens ERROR_VARIABLE tokens
      COMMAND_ERROR_IS_FATAL ANY)
    string(REGEX MATCHALL "raw_identifier[ \t]+'goto'[^<\n]*<[^>\n]*>" matches "${tokens}")
    foreach(match IN LISTS matches)
      string(REGEX REPLACE ".*<(.*):[0-9]+>" "\\1" place "${match}")
      list(APPEND errors "${place}: do not use goto [rule 1]")
    endforeach()
  endforeach()
  set(errors "${errors}" PARENT_SCOPE)
endfunction()

# Reports LVGL headers that are not public. Only the draw module can include them (ADR-0003).
# The headers that draw shows to other modules cannot include them.
function(check_private_lvgl folder files)
  foreach(file IN LISTS files)
    if(file MATCHES "^src/draw/" AND NOT file MATCHES "^src/draw/(include|internal)/")
      continue()
    endif()
    file(STRINGS "${folder}/${file}" includes REGEX "^[ \t]*#[ \t]*include[ \t]*[<\"]")
    foreach(include IN LISTS includes)
      string(REGEX REPLACE "^[^<\"]*[<\"]([^>\"]*).*" "\\1" header "${include}")
      cmake_path(GET header FILENAME name)
      if(name MATCHES "^lv(gl)?[_.]" AND NOT name MATCHES "^(lvgl|lv_conf|lv_version)\\.h$")
        list(APPEND errors
          "${file}: do not include ${header}. Use lvgl.h. Only src/draw can include other LVGL headers [private LVGL]")
      endif()
    endforeach()
  endforeach()
  set(errors "${errors}" PARENT_SCOPE)
endfunction()

# Reports recursion, also through more than one source file. The input is LLVM text.
# A call through a function pointer is not visible here.
function(check_recursion objects)
  set(functions "")
  set(number 0)
  foreach(object IN LISTS objects)
    math(EXPR number "${number} + 1")
    cmake_path(GET object STEM file_${number})
    file(STRINGS "${object}" lines REGEX "^define |^ .*call .* @[^ (]+\\(")
    set(caller "")
    foreach(line IN LISTS lines)
      if(NOT line MATCHES " @([A-Za-z0-9_.]+)\\(")
        continue()
      endif()
      set(name "${CMAKE_MATCH_1}")
      if(line MATCHES "^define ")
        # A static function belongs to its file, because two files can use the same name.
        set(caller "${name}")
        if(line MATCHES "^define internal ")
          set(caller "${number}/${name}")
        endif()
        list(APPEND functions "${caller}")
      else()
        list(APPEND "calls/${caller}" "${number}/${name}" "${name}")
      endif()
    endforeach()
  endforeach()
  list(REMOVE_DUPLICATES functions)
  # A variable for each function is much faster than a search in the list.
  foreach(function IN LISTS functions)
    set("is_left/${function}" TRUE)
  endforeach()

  while(TRUE)
    # Remove each function that calls no other function of the list. Only recursion and its callers stay.
    set(count -1)
    list(LENGTH functions new_count)
    while(NOT count EQUAL new_count)
      set(count ${new_count})
      set(left "")
      foreach(function IN LISTS functions)
        set("next/${function}" "")
        foreach(callee IN LISTS "calls/${function}")
          if(DEFINED "is_left/${callee}")
            set("next/${function}" "${callee}")
            list(APPEND left "${function}")
            break()
          endif()
        endforeach()
        if("${next/${function}}" STREQUAL "")
          unset("is_left/${function}")
        endif()
      endforeach()
      set(functions "${left}")
      list(LENGTH functions new_count)
    endwhile()
    if(count EQUAL 0)
      break()
    endif()

    # Each function calls another one of the list. Thus a walk always comes back to a function.
    list(GET functions 0 function)
    set(path "")
    while(NOT function IN_LIST path)
      list(APPEND path "${function}")
      set(function "${next/${function}}")
    endwhile()
    list(FIND path "${function}" start)
    list(SUBLIST path ${start} -1 path)
    list(REMOVE_ITEM functions ${path})
    foreach(item IN LISTS path)
      unset("is_left/${item}")
    endforeach()
    set(names "")
    foreach(item IN LISTS path function)
      if(item MATCHES "^([0-9]+)/(.*)")
        set(item "${CMAKE_MATCH_2} (${file_${CMAKE_MATCH_1}}.c)")
      endif()
      list(APPEND names "${item}")
    endforeach()
    list(JOIN names " -> " names)
    list(APPEND errors "recursion: ${names} [rule 1]")
  endwhile()
  set(errors "${errors}" PARENT_SCOPE)
endfunction()

# Compiles a target and runs clang-tidy on it. After a failure, `build_output` of the caller has the text.
# After a success, it checks the target for recursion.
function(check_build target object_pattern)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" --build "${build}" --target ${target} --parallel 6 -- -k 0
    OUTPUT_VARIABLE output ERROR_VARIABLE output RESULT_VARIABLE result)
  if(NOT result EQUAL 0)
    string(REGEX REPLACE "[^\n]*check_file\\.cmake\"? --[^\n]*\n" "" output "${output}")
    set(build_output "${output}" PARENT_SCOPE)
  else()
    file(STRINGS "${build}/compile_commands.json" lines REGEX "^ *\"output\": ")
    set(objects "")
    foreach(line IN LISTS lines)
      string(REGEX REPLACE "^ *\"output\": \"(.*)\".*" "\\1" object "${line}")
      cmake_path(ABSOLUTE_PATH object BASE_DIRECTORY "${build}")
      cmake_path(RELATIVE_PATH object BASE_DIRECTORY "${build}" OUTPUT_VARIABLE relative)
      if(relative MATCHES "${object_pattern}")
        list(APPEND objects "${object}")
      endif()
    endforeach()
    if(objects STREQUAL "")
      list(APPEND errors "compile_commands.json has no object files for ${target}")
    endif()
    check_recursion("${objects}")
  endif()
  set(errors "${errors}" PARENT_SCOPE)
endfunction()

# --- Tests of the checks

# Runs all checks on one folder in examples/. The errors must contain each expected text.
# Without an expected text, the example must pass.
function(test_example name)
  set(errors "")
  set(build_output "")
  file(GLOB_RECURSE files RELATIVE "${examples}/${name}" "${examples}/${name}/*.[ch]")
  check_goto("${examples}/${name}" "${files}")
  check_private_lvgl("${examples}/${name}" "${files}")
  check_build(example_${name} "^CMakeFiles/example_${name}\\.dir/")
  set(output "${errors}\n${build_output}")
  if(NOT ARGN AND NOT output STREQUAL "\n")
    message(NOTICE "${output}")
    message(FATAL_ERROR "The checks reject the good example ${name}.")
  endif()
  foreach(expected IN LISTS ARGN)
    string(FIND "${output}" "${expected}" position)
    if(position EQUAL -1)
      message(NOTICE "${output}")
      message(FATAL_ERROR "The checks do not report '${expected}' for the example ${name}.")
    endif()
  endforeach()
  message(STATUS "Example ${name}: correct")
endfunction()

function(test_checks)
  test_example(good)
  test_example(bad_goto "bad_goto.c:9: do not use goto" "bad_goto.c:19: do not use goto")
  test_example(bad_recursion
    "recursion: count_down (bad_recursion.c) -> count_down (bad_recursion.c)"
    "recursion: emp_example_even -> emp_example_odd -> emp_example_even")
  test_example(bad_length "function 'emp_example_long' exceeds" "readability-function-size")
  test_example(bad_return_value
    "bad_return_value.c:17:5: error: the value returned by this function should not be disregarded"
    "bad_return_value.c:18:5: error: the value returned by this function should not be disregarded"
    "bad_return_value.c:19:5: error: ignoring return value")
  test_example(bad_analysis "clang-analyzer-core.NullDereference")
  test_example(bad_private_lvgl
    "src/style/bad.c: do not include lv_draw_private.h"
    "src/draw/internal/bad.h: do not include src/draw/lv_draw_private.h")

  # A new example without a test here would prove nothing.
  file(GLOB folders RELATIVE "${examples}" "${examples}/*")
  list(LENGTH folders count)
  if(NOT count EQUAL 7)
    message(FATAL_ERROR "examples/ has ${count} folders, but test_checks tests 7.")
  endif()
endfunction()

# --- Start

find_program(EMP_CLANG clang REQUIRED)
cmake_path(GET EMP_CLANG PARENT_PATH clang_folder)
find_program(EMP_CLANG_TIDY clang-tidy HINTS "${clang_folder}" REQUIRED)
execute_process(COMMAND "${EMP_CLANG_TIDY}" --version OUTPUT_VARIABLE version COMMAND_ERROR_IS_FATAL ANY)
# Version 18 cannot check the return values of all functions.
if(NOT version MATCHES "version ([0-9]+)" OR CMAKE_MATCH_1 LESS 19)
  message(FATAL_ERROR "The code rule checks need clang-tidy 19 or later. Found: ${version}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}" -B "${build}" -G Ninja
    -D CMAKE_C_COMPILER=${EMP_CLANG} -D EMP_CLANG_TIDY=${EMP_CLANG_TIDY}
    -D CMAKE_BUILD_TYPE=Debug -D CMAKE_EXPORT_COMPILE_COMMANDS=ON
  COMMAND_ERROR_IS_FATAL ANY)

test_checks()

set(errors "")
set(build_output "")
file(GLOB_RECURSE files RELATIVE "${root}"
  "${root}/src/*.[ch]" "${root}/tests/*.[ch]" "${root}/examples/*.[ch]" "${root}/benchmarks/*.[ch]")
check_goto("${root}" "${files}")
check_private_lvgl("${root}" "${files}")
check_build(all "^empennage/")
if(NOT "${errors}${build_output}" STREQUAL "")
  list(JOIN errors "\n" errors)
  message(NOTICE "${build_output}\n${errors}")
  message(FATAL_ERROR "The code breaks the code rules. See docs/code-rules.md.")
endif()
message(STATUS "The code obeys the code rules that a tool can detect.")

# Deletes the results that no check used for 14 days.
string(TIMESTAMP now "%s")
file(GLOB passed "${build}/keep/passed/*")
foreach(file IN LISTS passed)
  file(TIMESTAMP "${file}" time "%s")
  math(EXPR age "${now} - ${time}")
  if(age GREATER 1209600)
    file(REMOVE "${file}")
  endif()
endforeach()
