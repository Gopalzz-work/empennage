emp_add_test(start_config MODULE start SOURCES test_config.c)
emp_add_test(start_stop MODULE start SOURCES test_start_stop.c)

# These tests open no window, thus they do not need a monitor. The tests of the platform module use the real driver.
set_property(TEST start_config start_stop APPEND PROPERTY ENVIRONMENT SDL_VIDEO_DRIVER=dummy)
