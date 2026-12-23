/* An app with two windows for the tests of a driver reset. The Vulkan library for tests returns the errors. */

#ifndef EMP_RESET_APP_H
#define EMP_RESET_APP_H

#include "vulkan_window.h"

enum { SETTLE_TIME = 300 /* milliseconds. The windows draw all changes. */ };

typedef struct reset_app {
    vulkan_spy_t *spy;
    test_window_t first;
    test_window_t second;
} reset_app_t;

/* Starts the app, and opens the windows. */
bool reset_app_start(reset_app_t *app);

/* The delay before a try becomes longer with each reset in a short time. A new start makes it short again. */
bool reset_app_start_again(reset_app_t *app);

/* Changes a box to a color that no other step used for it. */
void reset_app_change(test_window_t *window);

/* Returns true if the user sees the correct UI in both windows after a short time. */
bool reset_app_shows_windows(const reset_app_t *app);

/* The next calls of the Vulkan function return the error. */
void reset_app_fail(reset_app_t *app, const char *function, VkResult result, unsigned int count);

/* Returns true if the functions returned all errors. */
bool reset_app_has_failed(const reset_app_t *app);

/* Runs the app until Vulkan has started again one time. old_devices is the number of devices before the error. */
bool reset_app_is_repaired(const reset_app_t *app, unsigned int old_devices);

#endif
