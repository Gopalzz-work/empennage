emp_add_test(platform_keyboard MODULE platform SOURCES test_keyboard.c)
emp_add_test(platform_mouse MODULE platform SOURCES test_mouse.c)
emp_add_test(platform_touch MODULE platform SOURCES test_touch.c)

# The testkit has no function for these events of a user, thus the tests send them to emp_window_input.
emp_add_test(platform_held_input MODULE platform SOURCES test_held_input.c INTERNALS platform)
emp_add_test(platform_windows MODULE platform SOURCES test_windows.c INTERNALS platform)
