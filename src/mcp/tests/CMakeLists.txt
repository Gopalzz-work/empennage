emp_add_test(mcp_tree
  MODULE mcp
  SOURCES test_tree.c agent.c
  INTERNALS mcp
  LIBRARIES empennage::mcp)

emp_add_test(mcp_short_tree
  MODULE mcp
  SOURCES test_short_tree.c agent.c
  INTERNALS mcp
  LIBRARIES empennage::mcp)

emp_add_test(mcp_wait_for
  MODULE mcp
  SOURCES test_wait_for.c agent.c
  INTERNALS mcp
  LIBRARIES empennage::mcp)

# The test compares the answers with the panel of the inspector.
set(devtools_tests ${PROJECT_SOURCE_DIR}/src/devtools/tests)
emp_add_test(mcp_describe
  VULKAN
  MODULE mcp
  SOURCES test_describe.c agent.c ${devtools_tests}/inspector_view.c
  INTERNALS mcp
  LIBRARIES empennage::mcp empennage::devtools)
target_include_directories(test_mcp_describe PRIVATE ${devtools_tests})

emp_add_test(mcp_screenshot
  VULKAN
  MODULE mcp
  SOURCES test_screenshot.c agent.c
  INTERNALS mcp
  LIBRARIES empennage::mcp empennage::devtools)

emp_add_test(mcp_preview_style
  VULKAN
  MODULE mcp
  SOURCES test_preview_style.c agent.c
  INTERNALS mcp
  LIBRARIES empennage::mcp)

emp_add_test(mcp_preview_widget
  VULKAN
  MODULE mcp
  SOURCES test_preview_widget.c agent.c
  INTERNALS mcp
  LIBRARIES empennage::mcp)

# The connection. Each test has its own folder for the sockets.
set(platform_tests ${PROJECT_SOURCE_DIR}/src/platform/tests)
emp_add_test(mcp_input
  MODULE mcp
  SOURCES test_input.c agent.c ${platform_tests}/socket_folder.c
  INTERNALS mcp
  LIBRARIES empennage::mcp empennage::devtools SDL3::SDL3)
emp_use_socket_folder(mcp_input)
emp_add_test(mcp_server
  MODULE mcp
  SOURCES test_server.c ${platform_tests}/socket_folder.c ${platform_tests}/test_thread.c
  INTERNALS core platform
  LIBRARIES empennage::mcp SDL3::SDL3)
emp_use_socket_folder(mcp_server)

emp_add_test(mcp_log
  MODULE mcp
  SOURCES test_log.c agent.c ${platform_tests}/socket_folder.c
  INTERNALS mcp
  LIBRARIES empennage::mcp SDL3::SDL3)
emp_use_socket_folder(mcp_log)

# This test opens a window on the monitor. docs/testing.md describes it.
emp_add_test(mcp_idle
  NEEDS_SOFTWARE
  WINDOW
  ALONE
  MODULE mcp
  SOURCES test_idle.c ${platform_tests}/cpu_time.c ${platform_tests}/real_window.c
  LIBRARIES empennage::mcp SDL3::SDL3)
emp_use_socket_folder(mcp_idle)
set_property(TEST mcp_idle APPEND PROPERTY
  ENVIRONMENT "LSAN_OPTIONS=suppressions=${platform_tests}/system_leaks.supp:print_suppressions=0")

# The test starts the program and this app.
add_executable(mcp_test_app test_app.c)
emp_target_defaults(mcp_test_app)
target_link_libraries(mcp_test_app PRIVATE empennage::mcp empennage::mcp_headers empennage::devtools)
emp_add_test(mcp_program
  NEEDS_SOFTWARE
  MODULE mcp
  SOURCES test_program.c program_client.c ${platform_tests}/socket_folder.c
  LIBRARIES SDL3::SDL3)
emp_use_socket_folder(mcp_program)
add_dependencies(test_mcp_program empennage_mcp_program mcp_test_app)
target_compile_definitions(test_mcp_program PRIVATE
  EMP_MCP_PROGRAM="$<TARGET_FILE:empennage_mcp_program>"
  EMP_TEST_APP="$<TARGET_FILE:mcp_test_app>")
# The second run of the program has the checks of apps that do not answer.
emp_add_test_run(mcp_program_failures "test_mcp_program;failures" mcp "SDL_VIDEO_DRIVER=dummy")
emp_use_socket_folder(mcp_program_failures)
if(NOT EMP_RENDERER_SOFTWARE)
  set_tests_properties(mcp_program_failures PROPERTIES DISABLED ON)
endif()
# The tests wait for apps that do not run or do not answer, and for the full time of a call.
set_tests_properties(mcp_program mcp_program_failures mcp_server PROPERTIES TIMEOUT 180)
# The waits of these tests set the time of a parallel run, thus CTest starts them first.
set_tests_properties(mcp_program mcp_program_failures mcp_server PROPERTIES COST 20)
