# Tests of the repo and the build. The tests of a module are in src/<module>/tests.

emp_add_test(dependencies
  MODULE build
  SOURCES test_dependencies.c
  LIBRARIES SDL3::SDL3 Freetype::Freetype mimalloc-static Vulkan::Headers)

add_subdirectory(docs)

# The size check accepts a program below its limit and rejects a program above it. CMakeLists.txt is only a file with a size.
add_test(NAME size_check_accepts COMMAND ${CMAKE_COMMAND} -D NAME=test -D LIMIT=1000000
  -D "PROGRAM=${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" -P "${PROJECT_SOURCE_DIR}/tools/size/check.cmake")
add_test(NAME size_check_rejects COMMAND ${CMAKE_COMMAND} -D NAME=test -D LIMIT=10
  -D "PROGRAM=${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt" -P "${PROJECT_SOURCE_DIR}/tools/size/check.cmake")
set_tests_properties(size_check_rejects PROPERTIES PASS_REGULAR_EXPRESSION "bytes too large")
add_test(NAME sbom COMMAND ${CMAKE_COMMAND} -D "OUTPUT=${CMAKE_CURRENT_BINARY_DIR}/empennage.cdx.json"
  -P "${PROJECT_SOURCE_DIR}/tools/sbom/sbom.cmake")
set_tests_properties(size_check_accepts size_check_rejects sbom PROPERTIES LABELS build TIMEOUT 60)
add_subdirectory(headers)
