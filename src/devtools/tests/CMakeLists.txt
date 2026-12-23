# The focus group of a window is an internal function.
emp_add_test(devtools_inspector_open
  MODULE devtools
  SOURCES test_inspector_open.c inspector_view.c
  INTERNALS platform
  LIBRARIES empennage::devtools)

emp_add_test(devtools_inspector_values
  MODULE devtools
  SOURCES test_inspector_values.c inspector_view.c
  LIBRARIES empennage::devtools)

# docs/modules.md names the tickets that add VULKAN to this test.
emp_add_test(devtools_inspector_image
  MODULE devtools
  SOURCES test_inspector_image.c
  LIBRARIES empennage::devtools)

emp_add_test(devtools_inspector_untouched
  MODULE devtools
  SOURCES test_inspector_untouched.c inspector_view.c
  INTERNALS platform
  LIBRARIES empennage::devtools)

# SDL3 only starts a thread.
emp_add_test(devtools_theme_watch
  MODULE devtools
  SOURCES test_theme_watch.c
  INTERNALS core
  LIBRARIES empennage::devtools SDL3::SDL3)

# This test opens a window on the monitor. docs/testing.md describes it.
set(platform_tests ${PROJECT_SOURCE_DIR}/src/platform/tests)
emp_add_test(devtools_theme_watch_idle
  WINDOW
  MODULE devtools
  SOURCES test_theme_watch_idle.c ${platform_tests}/cpu_time.c ${platform_tests}/real_window.c
  LIBRARIES empennage::devtools SDL3::SDL3)
set_property(TEST devtools_theme_watch_idle APPEND PROPERTY
  ENVIRONMENT "LSAN_OPTIONS=suppressions=${platform_tests}/system_leaks.supp:print_suppressions=0")

foreach(test IN ITEMS devtools_theme_watch devtools_theme_watch_idle)
  target_compile_definitions(test_${test} PRIVATE
    EMP_EXAMPLE_THEME="${PROJECT_SOURCE_DIR}/examples/theme/brand.tokens.json")
endforeach()
