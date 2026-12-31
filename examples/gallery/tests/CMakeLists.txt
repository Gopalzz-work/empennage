# The tests of the gallery. They walk the table of the pages, thus a new page needs no change here.
add_library(gallery_steps STATIC gallery_steps.c)
emp_target_defaults(gallery_steps)
target_include_directories(gallery_steps PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(gallery_steps PUBLIC example_gallery_ui empennage::testkit)

emp_add_test(gallery_images MODULE gallery SOURCES test_images.c VULKAN LIBRARIES gallery_steps)
emp_add_test(gallery_keyboard MODULE gallery SOURCES test_keyboard.c LIBRARIES gallery_steps)
emp_add_test(gallery_layout MODULE gallery SOURCES test_layout.c VULKAN LIBRARIES gallery_steps)
emp_add_test(gallery_scroll MODULE gallery SOURCES test_scroll.c LIBRARIES gallery_steps)

# A coding agent uses the program of the gallery. The gallery then has the MCP server.
if(TARGET empennage::mcp)
  emp_add_test(gallery_agent
    MODULE gallery
    SOURCES test_agent.c
      ${PROJECT_SOURCE_DIR}/src/mcp/tests/program_client.c
      ${PROJECT_SOURCE_DIR}/src/platform/tests/socket_folder.c
    LIBRARIES SDL3::SDL3)
  emp_use_socket_folder(gallery_agent)
  add_dependencies(test_gallery_agent empennage_mcp_program example_gallery)
  target_compile_definitions(test_gallery_agent PRIVATE
    EMP_MCP_PROGRAM="$<TARGET_FILE:empennage_mcp_program>"
    EMP_GALLERY="$<TARGET_FILE:example_gallery>")
endif()
