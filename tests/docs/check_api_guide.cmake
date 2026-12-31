# Tests tools/api-guide/update.cmake:
# - The lists in docs/api-guide.md are up to date. If this fails, run cmake -P tools/api-guide/update.cmake.
# - The script finds each kind of change in a copy of the repo, and one run then updates the page.
#   cmake -D WORK=<folder for the copy> -P tests/docs/check_api_guide.cmake

cmake_minimum_required(VERSION 3.28)

if(NOT DEFINED WORK)
  message(FATAL_ERROR "Set WORK to a folder for the copy of the headers. The first lines of this file have an example.")
endif()
cmake_path(GET CMAKE_CURRENT_LIST_DIR PARENT_PATH root)
cmake_path(GET root PARENT_PATH root)
set(script "${root}/tools/api-guide/update.cmake")

execute_process(COMMAND "${CMAKE_COMMAND}" -D CHECK=ON -P "${script}" COMMAND_ERROR_IS_FATAL ANY)

function(expect_check passes description)
  execute_process(COMMAND "${CMAKE_COMMAND}" -D CHECK=ON -D "ROOT=${WORK}" -P "${script}" RESULT_VARIABLE result
    OUTPUT_VARIABLE output ERROR_VARIABLE output)
  if((passes AND NOT result EQUAL 0) OR (NOT passes AND result EQUAL 0))
    message(FATAL_ERROR "${description}. The result is ${result}:\n${output}")
  endif()
endfunction()

function(update_page)
  execute_process(COMMAND "${CMAKE_COMMAND}" -D "ROOT=${WORK}" -P "${script}" OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
endfunction()

# Replaces text in a file of the copy. The page must be old after it, and one run of the script must add all lines of ARGN.
function(expect_update file old new)
  file(READ "${WORK}/${file}" text)
  string(FIND "${text}" "${old}" position)
  if(position EQUAL -1)
    message(FATAL_ERROR "${file} does not have the text '${old}'. Correct this test.")
  endif()
  string(REPLACE "${old}" "${new}" text "${text}")
  file(WRITE "${WORK}/${file}" "${text}")
  expect_check(OFF "The page is old after the change of ${file}, but the check passed")
  update_page()
  file(READ "${WORK}/docs/api-guide.md" page)
  foreach(line IN LISTS ARGN)
    string(FIND "${page}" "${line}" position)
    if(position EQUAL -1)
      message(FATAL_ERROR "The page does not have '${line}' after the change of ${file}.")
    endif()
  endforeach()
endfunction()

file(REMOVE_RECURSE "${WORK}")
file(GLOB files RELATIVE "${root}" "${root}/src/*/include/empennage/*" "${root}/src/*/CMakeLists.txt" "${root}/cmake/*.cmake")
foreach(file IN LISTS files ITEMS CMakeLists.txt docs/api-guide.md)
  cmake_path(GET file PARENT_PATH folder)
  file(COPY "${root}/${file}" DESTINATION "${WORK}/${folder}")
endforeach()

expect_check(ON "The copy is equal to the repo, but the check failed")

expect_update(src/platform/include/empennage/window.h "emp_result_t emp_quit(void);"
  "emp_result_t emp_quit(void);\n\n/* A test. */\nemp_result_t emp_sample(const char *name,\n                        int count);"
  "emp_sample(const char *name, int count)")
expect_update(src/core/include/empennage/core.h "} emp_config_t;"
  "    const char *sample_file; /* The sample. NULL: none */\n\n    /* The value of [1]; it is {.a = 1}. */\n    int sample_value;\n    void (*on_sample)(int value);\n} emp_config_t;"
  "const char *sample_file" "The sample. NULL: none" "void (*on_sample)(int value)" "int sample_value" "The value of [1]\\; it is {.a = 1}")
expect_update(src/component/include/empennage/button.h "    EMP_BUTTON_DANGER\n" "    EMP_BUTTON_DANGER,\n    EMP_BUTTON_SAMPLE\n"
  "_DANGER, _SAMPLE")
expect_update(src/style/include/empennage/style_fields.inc "float opacity;"
  "float sample;          /* sample-<n>, px */\nfloat opacity;" "float sample" "/* px */")
expect_update(src/style/include/empennage/tokens.h "#define EMP_RADIUS_FULL "
  "#define EMP_RADIUS_SAMPLE {.radius = EMP_RADIUS_ID_FULL}\n#define EMP_RADIUS_FULL " "_SAMPLE")
expect_update(CMakeLists.txt "option(EMP_BUILD_TESTS "
  "set(EMP_SAMPLE one CACHE STRING \"Selects the sample\")\noption(EMP_SAMPLE_SWITCH \"Build the sample\" ON)\noption(EMP_BUILD_TESTS "
  "EMP_SAMPLE" "Selects the sample" "EMP_SAMPLE_SWITCH" "Build the sample")

# A new header without a list
file(WRITE "${WORK}/src/core/include/empennage/sample.h" "#ifndef EMPENNAGE_SAMPLE_H\n#define EMPENNAGE_SAMPLE_H\n\nint emp_new(void);\n\n#endif\n")
expect_check(OFF "A new header is not on the page, but the check passed")
update_page()
expect_check(ON "The page has the new header, but the check failed")
file(READ "${WORK}/docs/api-guide.md" page)
if(NOT page MATCHES "sample\\.h" OR NOT page MATCHES "int emp_new\\(void\\)")
  message(FATAL_ERROR "The page does not have the new header.")
endif()

# A name that does not exist any more, and a change of the page itself
file(REMOVE "${WORK}/src/core/include/empennage/sample.h")
expect_check(OFF "The page has the list of a header that does not exist, but the check passed")
file(COPY "${root}/docs/api-guide.md" DESTINATION "${WORK}/docs")
update_page()
file(READ "${WORK}/docs/api-guide.md" page)
string(REPLACE "emp_quit(void)" "emp_leave(void)" page "${page}")
file(WRITE "${WORK}/docs/api-guide.md" "${page}")
expect_check(OFF "A person changed a list of the page, but the check passed")
file(REMOVE_RECURSE "${WORK}")
