/* Start, stop and one step of the platform module. */

#ifndef EMP_INTERNAL_PLATFORM_H
#define EMP_INTERNAL_PLATFORM_H

#include <emp_internal/render_driver.h>
#include <empennage/core.h>
#include <empennage/window.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

/* Selects windowless mode for the next emp_start. Only the testkit calls it. In this mode:
 * - the module does not start SDL video, and the clipboard is in memory
 * - emp_window_open makes a display that has no window of the system
 * - the caller supplies the time with lv_tick_set_cb and the input with emp_window_input. */
void emp_platform_set_windowless(bool windowless);

/* Starts SDL3, sets the clock of LVGL, and reads the reduced motion setting. Only emp_start calls it. */
emp_result_t emp_platform_start(const emp_config_t *config);

/* Sets the renderer of all windows. No window is open. NULL: no renderer runs. */
void emp_platform_set_renderer(const emp_render_driver_t *driver);

/* Returns the active renderer, or NULL before emp_start. The testkit reads the frames through it. */
const emp_render_driver_t *emp_platform_renderer(void);

/* Replaces the renderer because it cannot show a window. reason is the error. Returns an error if no renderer runs now. */
typedef emp_result_t (*emp_renderer_fallback_fn_t)(emp_result_t reason);

/* Sets the function that replaces the renderer. emp_window_open calls it one time if the renderer cannot show the window and
 * no window is open. It then opens the window again. NULL selects none. */
void emp_platform_set_renderer_fallback(emp_renderer_fallback_fn_t fallback);

/* Changes a new display before the app gets its window. The first screen exists already. */
typedef void (*emp_display_setup_fn_t)(lv_display_t *display);

/* Sets the function that emp_window_open calls for each new display. NULL selects none. The platform module does not
 * know the theme module, thus emp_start connects them. */
void emp_platform_set_display_setup(emp_display_setup_fn_t setup);

/* Opens the queue of emp_post. emp_start calls it last, because a failed start does not handle messages.
 * emp_platform_close_windows closes the queue. */
void emp_platform_accept_messages(void);

/* Closes the queue of emp_post, handles all accepted messages, then closes all windows. It also deletes the displays
 * that the app made with LVGL. After this call no widget exists. emp_stop calls it before it stops the other modules. */
void emp_platform_close_windows(void);

/* Sets a function that ends the thread of a separate library, because emp_stop does not know this library. It runs one time in
 * the next emp_stop: after the last message, and before the windows close. Returns false if emp_stop runs already. The library
 * must not start its thread then. */
bool emp_platform_on_stop(void (*hook)(void));

/* Stops SDL3. */
void emp_platform_stop(void);

/* Only emp_stop calls it. If a callback of the app runs now, the platform module calls stop after it, and the function
 * returns true. Otherwise it returns false, and emp_stop must stop the modules itself. stop cannot fail, thus it returns
 * nothing. */
bool emp_platform_stop_later(void (*stop)(void));

/* Does one step of the event loop: waits for an event, but not longer than max_wait_ms or until the next LVGL timer,
 * then handles all events, messages and timers. emp_run calls it in a loop. The testkit calls it with 0 for each
 * frame. If a callback calls emp_stop, Empennage does not run after the step, and the caller must not use LVGL. The next
 * call returns EMP_ERROR_NOT_STARTED. */
emp_result_t emp_platform_step(uint32_t max_wait_ms);

/* For tests: returns the image that a window on Wayland showed last, in LV_COLOR_FORMAT_XRGB8888 without padding between the
 * rows. The compositor can still read it. Writes the size in display pixels. Returns NULL if there is no such image, and on
 * each other system: SDL_GetWindowSurface then has the image. */
uint8_t *emp_wayland_shown_image(const emp_window_t *window, int32_t *width, int32_t *height);

#endif
