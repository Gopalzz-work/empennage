/* Functions for the tests that show Vulkan images in a window of the system. */

#ifndef EMP_TEST_VULKAN_WINDOW_H
#define EMP_TEST_VULKAN_WINDOW_H

#include "vulkan_spy.h"

#include <SDL3/SDL_video.h>
#include <empennage/log.h>
#include <empennage/window.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

/* Loads the Vulkan library for tests and selects it for the next emp_start. The log functions below work after it. Returns NULL
 * after an error. */
vulkan_spy_t *emp_test_load_vulkan_spy(void);

/* Starts Empennage with the Vulkan renderer, the validation layers and the Vulkan library for tests. Each message of the
 * validation layers is a failed check. Returns NULL after an error. */
vulkan_spy_t *emp_test_start_vulkan_app(void);

/* Stops Empennage and checks that no swapchain is left. */
void emp_test_stop_vulkan_app(void);

/* Returns the number of log messages of this level since the start. */
unsigned int emp_test_log_count(emp_log_level_t level);

/* A window with a background and three boxes of 40 x 40 display pixels */
enum { TEST_BOX_COUNT = 3, TEST_BOX_SIZE = 40, TEST_BACKGROUND = 0x2040C0 };

typedef struct test_window {
    emp_window_t *window;
    SDL_Window *system_window;
    lv_display_t *display;
    lv_obj_t *boxes[TEST_BOX_COUNT];
    uint32_t colors[TEST_BOX_COUNT];
} test_window_t;

/* Opens a window of 320 x 240 logical pixels. */
void emp_test_open_window(test_window_t *window, const char *title, emp_present_mode_t mode);

/* Changes one box. This change is one area of 1600 pixels. */
void emp_test_set_color(test_window_t *window, int box, uint32_t color);

/* Returns true if the user sees the correct colors of all boxes and of the background, also in the last pixel. It looks one
 * time and does not run the app. */
bool emp_test_shows_now(const test_window_t *window);

/* Runs the app until emp_test_shows_now is true, but not longer than 2 s. */
bool emp_test_shows(const test_window_t *window);

/* Runs the app until the display has the size that the system gave to the window, and this size is width x height logical
 * pixels. Returns false after 2 s. */
bool emp_test_has_size(const test_window_t *window, int width, int height);

#endif
