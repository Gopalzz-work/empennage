# The pages. A new page is a new file in pages/ and one line in gallery_pages.inc.
file(GLOB pages CONFIGURE_DEPENDS pages/*.c)

# All but main.c, thus the tests use the same code as the app.
add_library(example_gallery_ui STATIC gallery.c gallery_pages.c gallery_tools.c ${pages})
emp_target_defaults(example_gallery_ui)
target_include_directories(example_gallery_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(example_gallery_ui PUBLIC empennage::empennage)

add_executable(example_gallery main.c)
emp_target_defaults(example_gallery)
target_link_libraries(example_gallery PRIVATE example_gallery_ui)
if(TARGET empennage::devtools)
  target_link_libraries(example_gallery PRIVATE empennage::devtools)
  target_compile_definitions(example_gallery PRIVATE GALLERY_DEVTOOLS)
endif()
if(TARGET empennage::mcp)
  target_link_libraries(example_gallery PRIVATE empennage::mcp)
  target_compile_definitions(example_gallery PRIVATE GALLERY_MCP)
endif()

if(TARGET empennage::testkit)
  add_subdirectory(tests)
endif()
