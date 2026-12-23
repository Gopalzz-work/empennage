add_subdirectory(empty)
add_subdirectory(gallery)
# fetch_content and subdirectory are projects of their own, and CI builds them. The tests use their source code.
if(TARGET empennage::testkit)
  add_subdirectory(tests)
endif()
