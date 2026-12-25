emp_add_test(mcp_tree
  MODULE mcp
  SOURCES test_tree.c agent.c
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
