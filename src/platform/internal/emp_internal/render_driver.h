/* The interface that a renderer supplies to the platform module and to the testkit. */

#ifndef EMP_INTERNAL_RENDER_DRIVER_H
#define EMP_INTERNAL_RENDER_DRIVER_H

#include <empennage/core.h>
#include <empennage/renderer.h>
#include <empennage/window.h>
#include <lvgl.h>
#include <stddef.h>
#include <stdint.h>

/* A message of the Vulkan validation layers starts with this text in the log. The testkit makes it a failed check. */
#define EMP_VALIDATION_PREFIX "Vulkan validation: "

/* A debug build writes an error with this start if the Vulkan renderer cannot draw an LVGL draw task. The testkit makes
 * it a failed check. */
#define EMP_UNSUPPORTED_PREFIX "Vulkan cannot draw: "

/* There are two drivers: software (platform module) and Vulkan (draw module). emp_start selects one of them, and all
 * windows use it. LVGL calculates the changed areas and calls the flush function that the driver sets. Thus an idle
 * display draws no frame. */
typedef struct emp_render_driver {
    /* Starts the renderer without a window. Returns EMP_ERROR_NO_VULKAN if no GPU is usable. After an error, nothing
     * runs. */
    emp_result_t (*start)(const emp_config_t *config);
    void (*stop)(void);

    /* Connects a new display: sets its buffers, its render mode and its flush function. window is NULL in windowless
     * mode. The driver then draws into its own image only. The driver handles LV_EVENT_RESOLUTION_CHANGED itself. */
    emp_result_t (*add_display)(lv_display_t *display, emp_window_t *window);

    /* The platform calls it before it deletes the display. */
    void (*remove_display)(lv_display_t *display);

    /* Copies the last frame of the display. A pixel has the 4 bytes red, green, blue and alpha. The rows have no
     * padding, thus size must be width * height * 4. */
    emp_result_t (*read_frame)(lv_display_t *display, uint8_t *pixels, size_t size);

    /* For tests: acts as if the GPU driver had reset, and marks all displays as changed. The software driver returns
     * EMP_ERROR_NOT_SUPPORTED. */
    emp_result_t (*simulate_reset)(void);

    /* The platform calls it at the end of each step. Returns an error one time if the renderer failed too often, and EMP_OK
     * otherwise. emp_run and emp_test_run return the error. */
    emp_result_t (*check)(void);

    void (*get_info)(emp_renderer_info_t *info);
} emp_render_driver_t;

/* The LVGL software renderer. */
extern const emp_render_driver_t emp_software_driver;

#endif
