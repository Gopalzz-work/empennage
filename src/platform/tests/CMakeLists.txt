emp_add_test(platform_keyboard MODULE platform SOURCES test_keyboard.c)
emp_add_test(platform_motion_setting MODULE platform SOURCES test_motion_setting.c INTERNALS core)
emp_add_test(platform_mouse MODULE platform SOURCES test_mouse.c)
emp_add_test(platform_touch MODULE platform SOURCES test_touch.c)

# These tests and platform_messages_window also run with the thread sanitizer in CI.
emp_add_test(platform_messages
  MODULE platform
  SOURCES test_messages.c test_thread.c
  INTERNALS platform
  LIBRARIES SDL3::SDL3)
emp_add_test(platform_wrong_thread MODULE platform SOURCES test_wrong_thread.c INTERNALS core LIBRARIES SDL3::SDL3)

# The testkit has no function for these events of a user, thus the tests send them to emp_window_input.
emp_add_test(platform_held_input MODULE platform SOURCES test_held_input.c INTERNALS platform)
emp_add_test(platform_windows MODULE platform SOURCES test_windows.c INTERNALS platform)

# These tests open a window on the monitor. They call SDL3 to act as the user. docs/testing.md describes them.
set(window_tests platform_real_window platform_event_loop platform_real_input platform_messages_window)
emp_add_test(platform_real_window
  WINDOW
  MODULE platform
  SOURCES test_real_window.c real_window.c
  LIBRARIES SDL3::SDL3)
emp_add_test(platform_event_loop
  WINDOW
  MODULE platform
  SOURCES test_event_loop.c real_window.c
  INTERNALS platform
  LIBRARIES SDL3::SDL3)
emp_add_test(platform_real_input
  WINDOW
  MODULE platform
  SOURCES test_real_input.c real_window.c
  LIBRARIES SDL3::SDL3)
emp_add_test(platform_messages_window
  WINDOW
  MODULE platform
  SOURCES test_messages_window.c real_window.c
  INTERNALS platform
  LIBRARIES SDL3::SDL3)

# A second X11 program acts as the user.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  find_package(X11)
  if(X11_XTest_FOUND)
    emp_add_test(platform_x11_window
      WINDOW
      MODULE platform
      SOURCES test_x11_window.c real_window.c
      LIBRARIES SDL3::SDL3 X11::X11 X11::Xtst)
    list(APPEND window_tests platform_x11_window)
  endif()
endif()
set_property(TEST ${window_tests} APPEND PROPERTY
  ENVIRONMENT "LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/system_leaks.supp:print_suppressions=0")
