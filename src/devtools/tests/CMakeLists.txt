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
