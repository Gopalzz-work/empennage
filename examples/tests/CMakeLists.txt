# These tests have golden images of the software renderer only.
# The apps of examples/fetch_content and examples/subdirectory in a windowless app.
emp_add_test(example_hello NEEDS_SOFTWARE MODULE example SOURCES test_hello.c)
emp_add_test(example_counter NEEDS_SOFTWARE MODULE example SOURCES test_counter.c)

# examples/app_with_test, with the warnings of Empennage and the code rules. Its golden image is in its own folder.
set(app_with_test "${CMAKE_CURRENT_SOURCE_DIR}/../app_with_test")
add_executable(example_app_with_test "${app_with_test}/main.c" "${app_with_test}/ui.c")
emp_target_defaults(example_app_with_test)
target_link_libraries(example_app_with_test PRIVATE empennage::empennage)
emp_add_test(example_app_with_test_ui NEEDS_SOFTWARE MODULE example SOURCES "${app_with_test}/test_ui.c" "${app_with_test}/ui.c")
set_tests_properties(example_app_with_test_ui PROPERTIES
  ENVIRONMENT_MODIFICATION "EMP_TEST_GOLDEN_DIR=set:${app_with_test}/golden")

# examples/starter, in the same way. With the MCP server, it is the debug build of the app.
set(starter "${CMAKE_CURRENT_SOURCE_DIR}/../starter")
add_executable(example_starter "${starter}/main.c" "${starter}/ui.c")
emp_target_defaults(example_starter)
target_link_libraries(example_starter PRIVATE empennage::empennage)
if(EMP_BUILD_MCP)
  target_link_libraries(example_starter PRIVATE empennage::devtools empennage::mcp)
  target_compile_definitions(example_starter PRIVATE STARTER_DEVTOOLS)
endif()
emp_add_test(example_starter_ui NEEDS_SOFTWARE MODULE example SOURCES "${starter}/test_ui.c" "${starter}/ui.c")
set_tests_properties(example_starter_ui PROPERTIES
  ENVIRONMENT_MODIFICATION "EMP_TEST_GOLDEN_DIR=set:${starter}/golden")
