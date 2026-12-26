# The program empennage_mcp, which a coding agent starts. The linker takes only the tool table, JSON and the sockets from the
# libraries.
add_executable(empennage_mcp_program main.c emp_mcp_app.c emp_mcp_schema.c)
emp_target_defaults(empennage_mcp_program)
set_target_properties(empennage_mcp_program PROPERTIES OUTPUT_NAME empennage_mcp)
target_include_directories(empennage_mcp_program PRIVATE ${PROJECT_SOURCE_DIR}/src/mcp)
target_link_libraries(empennage_mcp_program PRIVATE empennage::mcp empennage::mcp_headers)
