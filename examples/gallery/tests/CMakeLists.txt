# The tests of the gallery. They walk the table of the pages, thus a new page needs no change here.
add_library(gallery_steps STATIC gallery_steps.c)
emp_target_defaults(gallery_steps)
target_include_directories(gallery_steps PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(gallery_steps PUBLIC example_gallery_ui empennage::testkit)

emp_add_test(gallery_images MODULE gallery SOURCES test_images.c VULKAN LIBRARIES gallery_steps)
emp_add_test(gallery_keyboard MODULE gallery SOURCES test_keyboard.c LIBRARIES gallery_steps)
emp_add_test(gallery_layout MODULE gallery SOURCES test_layout.c VULKAN LIBRARIES gallery_steps)
emp_add_test(gallery_scroll MODULE gallery SOURCES test_scroll.c LIBRARIES gallery_steps)
if(TARGET empennage::mcp)
  set(mcp_tests ${PROJECT_SOURCE_DIR}/src/mcp/tests)
  emp_add_test(gallery_agent
    MODULE gallery
    SOURCES test_agent.c ${mcp_tests}/agent.c
    INTERNALS mcp
    LIBRARIES gallery_steps empennage::mcp)
  target_include_directories(test_gallery_agent PRIVATE ${mcp_tests})
endif()
