# Tests of the repo and the build. The tests of a module are in src/<module>/tests.

emp_add_test(dependencies
  MODULE build
  SOURCES test_dependencies.c
  LIBRARIES SDL3::SDL3 Freetype::Freetype mimalloc-static Vulkan::Headers)

add_subdirectory(docs)
add_subdirectory(headers)
