emp_add_module(mcp
  STANDALONE
  SOURCES
    emp_mcp_call.c
    emp_mcp_create.c
    emp_mcp_describe.c
    emp_mcp_input.c
    emp_mcp_log.c
    emp_mcp_message.c
    emp_mcp_preview.c
    emp_mcp_screenshot.c
    emp_mcp_search.c
    emp_mcp_server.c
    emp_mcp_tools.c
    emp_mcp_tree.c
    emp_mcp_value.c
    emp_mcp_wait.c
    emp_mcp_widgets.c
  DEPENDS core platform style theme component devtools
  LIBRARIES lvgl::lvgl empennage::devtools)

add_subdirectory(program)
