/* A windowless app on the Vulkan library for tests, which returns errors. */

#ifndef EMP_FAILING_APP_H
#define EMP_FAILING_APP_H

#include "../../platform/tests/vulkan_spy.h"

#include <stdbool.h>
#include <stdint.h>

enum {
    FAILING_APP_WIDTH = 200,
    FAILING_APP_HEIGHT = 120,
    FRAME_SIZE = FAILING_APP_WIDTH * FAILING_APP_HEIGHT * 4,
    STABLE_TIME = 11000 /* milliseconds. The next error then starts a new series of tries. */
};

/* A Vulkan function and its error */
typedef struct failure {
    const char *function;
    VkResult result;
} failure_t;

/* Starts the app with a label and a button. Returns NULL after an error. */
vulkan_spy_t *failing_app_start(void);

/* Stops the app and checks that no object of Vulkan is left. */
void failing_app_stop(void);

/* Changes the text of the label. The first text is "Altitude". */
void failing_app_set_text(const char *text);

/* Copies the last frame. Returns false if the renderer has no valid frame. */
bool failing_app_capture(uint8_t *pixels);

/* Returns true if the last frame is equal to the first one. */
bool failing_app_shows_ui(void);

/* The driver resets, and the first try to start Vulkan again fails. */
void failing_app_fail_first_try(void);

#endif
