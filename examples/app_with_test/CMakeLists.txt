# A small app with a test. This folder is a project of its own:
#   cmake -S examples/app_with_test -B build/app_with_test
#   cmake --build build/app_with_test --config Debug
#   ctest --test-dir build/app_with_test -C Debug --output-on-failure

cmake_minimum_required(VERSION 3.28)
project(app_with_test LANGUAGES C)

# In your app, this can be a git submodule, for example third_party/empennage.
set(EMPENNAGE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." CACHE PATH "Folder with the source code of Empennage")
set(EMP_BUILD_TESTKIT ON) # The library empennage::testkit, without the tests of Empennage
add_subdirectory("${EMPENNAGE_DIR}" empennage)

# The app and its test use the same UI code.
add_executable(app_with_test main.c ui.c)
target_link_libraries(app_with_test PRIVATE empennage::empennage)

add_executable(test_ui test_ui.c ui.c)
target_link_libraries(test_ui PRIVATE empennage::testkit)
set_target_properties(app_with_test test_ui PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)

enable_testing()
add_test(NAME ui COMMAND test_ui)
set_tests_properties(ui PROPERTIES ENVIRONMENT
  "EMP_TEST_GOLDEN_DIR=${CMAKE_CURRENT_SOURCE_DIR}/golden;EMP_TEST_OUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/test-images")
