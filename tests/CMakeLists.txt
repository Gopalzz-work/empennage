# Tests of the repo and the build. The tests of a module are in src/<module>/tests.

emp_add_test(dependencies
  MODULE build
  SOURCES test_dependencies.c
  LIBRARIES SDL3::SDL3 Freetype::Freetype mimalloc-static $<$<BOOL:${EMP_RENDERER_VULKAN}>:Vulkan::Headers>)
target_compile_definitions(test_dependencies PRIVATE ${emp_renderer_definitions})

add_subdirectory(docs)

# A build without a renderer stops with a clear message.
add_test(NAME no_renderer COMMAND ${CMAKE_COMMAND} -G "${CMAKE_GENERATOR}" -D "CMAKE_C_COMPILER=${CMAKE_C_COMPILER}"
  -D EMP_RENDERER_VULKAN=OFF -D EMP_RENDERER_SOFTWARE=OFF
  -S "${PROJECT_SOURCE_DIR}" -B "${CMAKE_CURRENT_BINARY_DIR}/no_renderer")
set_tests_properties(no_renderer PROPERTIES LABELS build TIMEOUT 120
  PASS_REGULAR_EXPRESSION "EMP_RENDERER_VULKAN and EMP_RENDERER_SOFTWARE are both off")

# A wrong name of the font stops with a clear message.
add_test(NAME wrong_font COMMAND ${CMAKE_COMMAND} -G "${CMAKE_GENERATOR}" -D "CMAKE_C_COMPILER=${CMAKE_C_COMPILER}"
  -D EMP_FONT=Latin -S "${PROJECT_SOURCE_DIR}" -B "${CMAKE_CURRENT_BINARY_DIR}/wrong_font")
set_tests_properties(wrong_font PROPERTIES LABELS build TIMEOUT 120
  PASS_REGULAR_EXPRESSION "EMP_FONT is \"Latin\"")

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
