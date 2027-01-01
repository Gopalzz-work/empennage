add_subdirectory(empty)
add_subdirectory(gallery)
# app_with_test, fetch_content, starter and subdirectory are projects of their own, and CI builds them. The tests use their source code.
if(EMP_BUILD_TESTS)
  add_subdirectory(tests)
endif()
