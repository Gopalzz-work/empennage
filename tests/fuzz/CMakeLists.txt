# Fuzz tests with libFuzzer. docs/testing.md describes how to run them and how to repeat a failure.

if(NOT CMAKE_C_COMPILER_ID STREQUAL "Clang")
  message(FATAL_ERROR "EMP_BUILD_FUZZERS needs Clang.")
endif()

set(EMP_FUZZ_SECONDS 30 CACHE STRING "The time that CTest runs each fuzz test")

# emp_add_fuzz_test(<name> SOURCES <file>... SEEDS <folder> [INTERNALS <module>...] [ARGUMENTS <argument>...])
# The seeds are correct inputs. libFuzzer changes them. It writes new inputs only to the build folder.
function(emp_add_fuzz_test name)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "SEEDS" "SOURCES;INTERNALS;ARGUMENTS")
  add_executable(fuzz_${name} ${arg_SOURCES})
  emp_target_defaults(fuzz_${name})
  target_link_libraries(fuzz_${name} PRIVATE empennage::empennage)
  foreach(module IN LISTS arg_INTERNALS)
    target_link_libraries(fuzz_${name} PRIVATE empennage::${module}_headers)
  endforeach()
  target_link_options(fuzz_${name} PRIVATE -fsanitize=fuzzer)
  set(corpus "${CMAKE_CURRENT_BINARY_DIR}/corpus/${name}")
  file(MAKE_DIRECTORY "${corpus}" "${CMAKE_CURRENT_BINARY_DIR}/failures")
  math(EXPR timeout "${EMP_FUZZ_SECONDS} + 60")
  add_test(NAME fuzz_${name} COMMAND fuzz_${name}
    -max_total_time=${EMP_FUZZ_SECONDS} -timeout=10 -print_final_stats=1
    "-artifact_prefix=${CMAKE_CURRENT_BINARY_DIR}/failures/${name}-"
    ${arg_ARGUMENTS} "${corpus}" "${arg_SEEDS}")
  set_tests_properties(fuzz_${name} PROPERTIES LABELS fuzz TIMEOUT ${timeout})
endfunction()

emp_add_fuzz_test(theme_file SOURCES fuzz_theme_file.c SEEDS "${PROJECT_SOURCE_DIR}/examples/theme"
  ARGUMENTS "-dict=${CMAKE_CURRENT_SOURCE_DIR}/theme_file.dict" -max_len=8192)
emp_add_fuzz_test(utf8 SOURCES fuzz_utf8.c SEEDS "${CMAKE_CURRENT_SOURCE_DIR}/seeds/utf8" INTERNALS platform
  ARGUMENTS -max_len=64)
emp_add_fuzz_test(font SOURCES fuzz_font.c SEEDS "${PROJECT_SOURCE_DIR}/src/text/tests/fonts" INTERNALS core text
  ARGUMENTS -max_len=4096)
emp_add_fuzz_test(json SOURCES fuzz_json.c SEEDS "${PROJECT_SOURCE_DIR}/examples/theme" INTERNALS core
  ARGUMENTS "-dict=${CMAKE_CURRENT_SOURCE_DIR}/theme_file.dict" -max_len=8192)
