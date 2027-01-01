# A starter app. Copy this folder to start your own app. These commands work in the copy:
#   cmake -S . -B build -D CMAKE_BUILD_TYPE=Debug
#   cmake --build build --config Debug --parallel 4
#   ctest --test-dir build -C Debug --output-on-failure

cmake_minimum_required(VERSION 3.28)
project(starter LANGUAGES C)

set(EMP_BUILD_TESTKIT ON) # The library empennage::testkit, for the test
set(EMP_BUILD_DEVTOOLS ON) # The inspector and the MCP server, only for the debug build
set(EMP_BUILD_MCP ON)

include(FetchContent)
FetchContent_Declare(empennage
  GIT_REPOSITORY https://github.com/Gopalzz-work/empennage.git
  GIT_TAG main # No release exists yet. The full hash of a commit gives the same code in each build.
)
FetchContent_MakeAvailable(empennage)

# The app and its test use the same UI code.
add_executable(starter main.c ui.c)
target_link_libraries(starter PRIVATE empennage::empennage)
# Each program of the user can read the texts of an app with the MCP server. Thus the release build does not have it.
target_link_libraries(starter PRIVATE $<$<CONFIG:Debug>:empennage::devtools> $<$<CONFIG:Debug>:empennage::mcp>)
target_compile_definitions(starter PRIVATE $<$<CONFIG:Debug>:STARTER_DEVTOOLS>)

add_executable(test_ui test_ui.c ui.c)
target_link_libraries(test_ui PRIVATE empennage::testkit)
set_target_properties(starter test_ui PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)

enable_testing()
add_test(NAME ui COMMAND test_ui)
set_tests_properties(ui PROPERTIES ENVIRONMENT
  "EMP_TEST_GOLDEN_DIR=${CMAKE_CURRENT_SOURCE_DIR}/golden;EMP_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/test-images")

# Copies the program that .mcp.json starts. A coding agent keeps it open, thus it is not in the build folder.
add_custom_target(mcp_program
  COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/mcp"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:empennage_mcp_program> "${CMAKE_CURRENT_SOURCE_DIR}/mcp"
  VERBATIM)
