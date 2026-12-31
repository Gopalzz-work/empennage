emp_add_test(platform_clipboard MODULE platform SOURCES test_clipboard.c)
emp_add_test(platform_keyboard MODULE platform SOURCES test_keyboard.c)
emp_add_test(platform_focus MODULE platform SOURCES test_focus.c)
emp_add_test(platform_focus_group MODULE platform SOURCES test_focus_group.c INTERNALS platform)
emp_add_test(platform_enter_release MODULE platform SOURCES test_enter_release.c)
emp_add_test(platform_motion_setting NEEDS_SOFTWARE MODULE platform SOURCES test_motion_setting.c INTERNALS core)
emp_add_test(platform_mouse MODULE platform SOURCES test_mouse.c)
emp_add_test(platform_touch MODULE platform SOURCES test_touch.c)

emp_add_test(platform_error_messages MODULE platform SOURCES test_error_messages.c INTERNALS platform)
emp_add_test(platform_scale MODULE platform SOURCES test_scale.c)
emp_add_test(platform_plain_widget_scale MODULE platform SOURCES test_plain_widget_scale.c)
emp_add_test(platform_low_memory NEEDS_SOFTWARE MODULE platform SOURCES test_low_memory.c INTERNALS core platform)

# These tests, platform_messages_window and platform_stop_window also run with the thread sanitizer in CI.
emp_add_test(platform_messages
  NEEDS_SOFTWARE
  MODULE platform
  SOURCES test_messages.c test_thread.c
  INTERNALS platform
  LIBRARIES SDL3::SDL3)
emp_add_test(platform_stop_in_callback
  MODULE platform
  SOURCES test_stop_in_callback.c test_thread.c
  INTERNALS platform)
emp_add_test(platform_wrong_thread MODULE platform SOURCES test_wrong_thread.c INTERNALS core platform LIBRARIES SDL3::SDL3)

# The MCP server uses these sockets.
if(EMP_BUILD_MCP)
  emp_add_test(platform_local_socket
    MODULE platform
    SOURCES test_local_socket.c socket_folder.c test_thread.c
    INTERNALS core platform
    LIBRARIES SDL3::SDL3)
  emp_use_socket_folder(platform_local_socket)
endif()

# A build has the code of file.h only if a module uses it. The test also runs with the thread sanitizer in CI.
if(EMP_RENDERER_VULKAN OR EMP_BUILD_DEVTOOLS)
  emp_add_test(platform_file MODULE platform SOURCES test_file.c INTERNALS platform LIBRARIES SDL3::SDL3)
endif()

# The testkit has no function for these events of a user, thus the tests send them to emp_window_input.
emp_add_test(platform_held_input MODULE platform SOURCES test_held_input.c INTERNALS platform)
emp_add_test(platform_windows MODULE platform SOURCES test_windows.c INTERNALS platform)
emp_add_test(platform_window_order MODULE platform SOURCES test_window_order.c INTERNALS platform)

# These tests open a window on the monitor. They call SDL3 to act as the user. docs/testing.md describes them.
set(window_tests
  platform_real_window platform_event_loop platform_real_input platform_real_focus platform_real_windows
  platform_messages_window platform_stop_window platform_window_options)
emp_add_test(platform_window_options
  NEEDS_SOFTWARE
  WINDOW
  MODULE platform
  SOURCES test_window_options.c real_window.c
  LIBRARIES SDL3::SDL3)
emp_add_test(platform_real_window
  NEEDS_SOFTWARE
  WINDOW
  MODULE platform
  SOURCES test_real_window.c real_window.c window_image.c
  INTERNALS platform
  LIBRARIES SDL3::SDL3)
emp_add_test(platform_event_loop
  NEEDS_SOFTWARE
  WINDOW
  ALONE
  MODULE platform
  SOURCES test_event_loop.c cpu_time.c real_window.c
  INTERNALS platform
  LIBRARIES SDL3::SDL3)
emp_add_test(platform_real_input
  NEEDS_SOFTWARE
  WINDOW
  MODULE platform
  SOURCES test_real_input.c real_window.c
  LIBRARIES SDL3::SDL3)
emp_add_test(platform_real_focus
  NEEDS_SOFTWARE
  WINDOW
  MODULE platform
  SOURCES test_real_focus.c real_window.c
  LIBRARIES SDL3::SDL3)
emp_add_test(platform_messages_window
  NEEDS_SOFTWARE
  WINDOW
  MODULE platform
  SOURCES test_messages_window.c real_window.c
  INTERNALS platform
  LIBRARIES SDL3::SDL3)
emp_add_test(platform_stop_window
  NEEDS_SOFTWARE
  WINDOW
  MODULE platform
  SOURCES test_stop_window.c real_window.c
  LIBRARIES SDL3::SDL3)

emp_add_test(platform_real_windows
  NEEDS_SOFTWARE
  WINDOW
  MODULE platform
  SOURCES test_real_windows.c real_window.c window_image.c
  INTERNALS platform
  LIBRARIES SDL3::SDL3)

emp_add_test(platform_pixel_order
  NEEDS_SOFTWARE
  WINDOW
  MODULE platform
  SOURCES test_pixel_order.c real_window.c font_settings_$<IF:$<BOOL:${WIN32}>,win32,x11>.c
  INTERNALS platform
  LIBRARIES SDL3::SDL3)
list(APPEND window_tests platform_pixel_order)
if(NOT WIN32)
  target_compile_definitions(test_platform_pixel_order PRIVATE _POSIX_C_SOURCE=200809L) # The test uses setenv.
endif()

# The test reads the memory map of its process, and it stops the compositor for a short time.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  emp_add_test(platform_wayland_image
    NEEDS_SOFTWARE
    WINDOW
    MODULE platform
    SOURCES test_wayland_image.c real_window.c window_image.c
    INTERNALS core platform
    LIBRARIES SDL3::SDL3)
  target_compile_definitions(test_platform_wayland_image PRIVATE _POSIX_C_SOURCE=200809L) # The test sends signals.
  list(APPEND window_tests platform_wayland_image)
endif()

# A second X11 program acts as the user.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  find_package(X11)
  if(X11_XTest_FOUND)
    emp_add_test(platform_x11_window
      NEEDS_SOFTWARE
      WINDOW
      MODULE platform
      SOURCES test_x11_window.c real_window.c
      LIBRARIES SDL3::SDL3 X11::X11 X11::Xtst)
    list(APPEND window_tests platform_x11_window)
  endif()
endif()

# The other program does not use SDL3, thus each system has its own.
if(WIN32)
  emp_add_test(platform_real_clipboard
    NEEDS_SOFTWARE
    WINDOW
    MODULE platform
    SOURCES test_real_clipboard.c real_window.c other_program_win32.c
    LIBRARIES SDL3::SDL3)
  emp_add_test(platform_drag
    NEEDS_SOFTWARE
    WINDOW
    MODULE platform
    SOURCES test_drag_win32.c real_window.c test_thread.c
    LIBRARIES SDL3::SDL3)
  list(APPEND window_tests platform_real_clipboard platform_drag)
elseif(X11_FOUND)
  emp_add_test(platform_real_clipboard
    NEEDS_SOFTWARE
    WINDOW
    MODULE platform
    SOURCES test_real_clipboard.c real_window.c other_program_x11.c
    LIBRARIES SDL3::SDL3 X11::X11)
  target_compile_definitions(test_platform_real_clipboard PRIVATE _POSIX_C_SOURCE=200809L) # The test starts a process.
  list(APPEND window_tests platform_real_clipboard)
endif()

# These tests show Vulkan images in a window. vulkan_spy is a Vulkan library that the tests load while they run.
if(EMP_RENDERER_VULKAN AND (WIN32 OR X11_FOUND))
  add_library(vulkan_spy MODULE vulkan_spy.c vulkan_faults.c)
  emp_target_defaults(vulkan_spy)
  target_link_libraries(vulkan_spy PRIVATE Vulkan::Headers ${CMAKE_DL_LIBS})
  if(MSVC)
    target_link_options(vulkan_spy PRIVATE /EXPORT:vkGetInstanceProcAddr /EXPORT:emp_test_vulkan_spy)
  elseif(UNIX)
    target_compile_definitions(vulkan_spy PRIVATE _POSIX_C_SOURCE=200809L) # The library waits with nanosleep.
  endif()
  foreach(name IN ITEMS vulkan_window vulkan_window_errors vulkan_windows vulkan_slow_window vulkan_window_order
      vulkan_components vulkan_pixel_order vulkan_fallback vulkan_reset vulkan_reset_windows)
    emp_add_test(platform_${name}
      WINDOW
      VULKAN_ONLY
      MODULE platform
      SOURCES test_${name}.c vulkan_window.c vulkan_spy_loader.c real_window.c system_user_$<IF:$<BOOL:${WIN32}>,win32,x11>.c
      INTERNALS core platform
      LIBRARIES SDL3::SDL3 Vulkan::Headers $<$<BOOL:${X11_FOUND}>:X11::X11>)
    emp_use_vulkan_spy(platform_${name})
    if(EMP_TEST_VULKAN)
      list(APPEND window_tests platform_${name}_vulkan)
    endif()
  endforeach()
  if(TEST platform_vulkan_slow_window_vulkan)
    # The test measures again if the load of the computer changes.
    set_tests_properties(platform_vulkan_slow_window_vulkan PROPERTIES TIMEOUT 180)
    # These tests measure frame rates and CPU time or count frames, as a test with the word ALONE.
    set_tests_properties(platform_vulkan_slow_window_vulkan platform_vulkan_reset_windows_vulkan platform_vulkan_window_vulkan
      PROPERTIES RUN_SERIAL ON)
  endif()
  if(TEST platform_vulkan_reset_vulkan)
    # Alone it needs 30 s. Other tests that use the GPU at the same time make each restart slower.
    set_tests_properties(platform_vulkan_reset_vulkan PROPERTIES TIMEOUT 180)
  endif()
  # These tests compare the window with the software renderer, or it replaces Vulkan.
  if(NOT EMP_RENDERER_SOFTWARE)
    set_tests_properties(platform_vulkan_components_vulkan platform_vulkan_fallback_vulkan PROPERTIES DISABLED ON)
  endif()
  foreach(name IN ITEMS vulkan_reset vulkan_reset_windows)
    if(TARGET test_platform_${name})
      target_sources(test_platform_${name} PRIVATE reset_app.c cpu_time.c)
    endif()
  endforeach()
endif()

set_property(TEST ${window_tests} APPEND PROPERTY
  ENVIRONMENT "LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/system_leaks.supp:print_suppressions=0")
