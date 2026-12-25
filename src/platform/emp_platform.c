#include "post_private.h"
#include "focus_private.h"
#include "window_private.h"

#include <emp_internal/core.h>
#include <emp_internal/input.h>
#include <emp_internal/log.h>
#include <emp_internal/platform.h>
#include <emp_internal/system.h>

#include <stddef.h>

enum { DISPLAYS_MAX = 1000 /* more than each app needs */ };

static const emp_render_driver_t *render_driver;
static const emp_window_system_t *window_system;
static emp_subpixel_t subpixel_text; /* the value of emp_config_t */
static void (*stop_hook)(void); /* emp_platform_on_stop */
static bool windowless_requested;
static bool runs;           /* emp_run runs now. */
static bool quit_requested; /* The app called emp_quit. */

void emp_platform_set_windowless(bool windowless)
{
    windowless_requested = windowless;
}

emp_result_t emp_platform_start(const emp_config_t *config)
{
    subpixel_text = config->subpixel_text;
    const emp_window_system_t *system = windowless_requested ? &emp_windowless_system : &emp_sdl_window_system;
    windowless_requested = false;
    const emp_result_t result = system->start();
    window_system = result == EMP_OK ? system : NULL;
    if (result == EMP_OK && system->visible) { /* In windowless mode, the testkit sets the value. */
        emp_system_set_reduced_motion(emp_read_reduced_motion());
    }
    return result;
}

const emp_window_system_t *emp_platform_window_system(void)
{
    return window_system;
}

emp_subpixel_t emp_platform_subpixel_text(void)
{
    return subpixel_text;
}

void emp_platform_set_renderer(const emp_render_driver_t *driver)
{
    render_driver = driver;
}

const emp_render_driver_t *emp_platform_renderer(void)
{
    return render_driver;
}

void emp_platform_close_windows(void)
{
    emp_windows_begin_callbacks(); /* A handler can close a window. */
    emp_messages_finish();
    if (stop_hook != NULL) {
        stop_hook();
    }
    emp_windows_end_callbacks();
    emp_windows_close_all();
    /* Each round deletes one display. A callback can make new ones. LVGL deletes the rest at its stop. */
    lv_display_t *display = lv_display_get_next(NULL);
    for (int i = 0; i < DISPLAYS_MAX && display != NULL; i++) {
        lv_display_delete(display);
        display = lv_display_get_next(NULL);
    }
    emp_focus_end_callbacks();
}

void emp_platform_stop(void)
{
    render_driver = NULL;
    emp_platform_set_renderer_fallback(NULL);
    emp_platform_set_input_filter(NULL);
    emp_platform_on_end_callbacks(NULL);
    stop_hook = NULL;
    window_system->stop();
    window_system = NULL;
}

bool emp_platform_on_stop(void (*hook)(void))
{
    if (!emp_messages_open()) {
        return false;
    }
    stop_hook = hook;
    return true;
}

bool emp_platform_stop_later(void (*stop)(void))
{
    const bool waits = emp_windows_stop_later(stop);
    quit_requested = quit_requested || waits; /* After the stop, emp_run must not look at the windows. */
    return waits;
}

bool emp_platform_step_must_end(void)
{
    return (runs && quit_requested) || emp_windows_end_waits();
}

emp_result_t emp_platform_step(uint32_t max_wait_ms)
{
    const emp_result_t check = emp_check_ui_call();
    if (check != EMP_OK) {
        return check;
    }
    if (window_system == NULL) {
        return EMP_ERROR_NOT_SUPPORTED;
    }
    emp_windows_begin_callbacks();
    emp_result_t result = window_system->handle_events(emp_messages_waiting() ? 0U : max_wait_ms);
    emp_messages_handle();
    (void)lv_timer_handler(); /* It returns the time until the next timer. */
    if (window_system->draw != NULL) {
        window_system->draw();
    }
    if (result == EMP_OK && render_driver != NULL) {
        result = render_driver->check();
    }
    emp_windows_end_callbacks(); /* It can stop the app. */
    return result;
}

emp_result_t emp_run(void)
{
    const emp_result_t check = emp_check_ui_call();
    if (check != EMP_OK) {
        return check;
    }
    if (runs) {
        emp_log(EMP_LOG_ERROR, "emp_run runs already. A callback cannot call it.");
        return EMP_ERROR_ALREADY_STARTED;
    }
    if (!window_system->visible) {
        emp_log(EMP_LOG_ERROR, "A windowless app has no event loop. Its time moves only in emp_test_run.");
        return EMP_ERROR_NOT_SUPPORTED;
    }
    runs = true;
    quit_requested = false;
    emp_result_t result = EMP_OK;
    while (result == EMP_OK && !quit_requested && emp_windows_any_open()) {
        result = emp_platform_step(UINT32_MAX);
    }
    runs = false;
    return result;
}

emp_result_t emp_quit(void)
{
    const emp_result_t check = emp_check_ui_call();
    if (check == EMP_OK) {
        quit_requested = true;
    }
    return check;
}

emp_result_t emp_renderer_info(emp_renderer_info_t *info)
{
    const emp_result_t check = emp_check_ui_call();
    if (check != EMP_OK) {
        return check;
    }
    if (info == NULL) {
        emp_log(EMP_LOG_ERROR, "emp_renderer_info needs a place for the result.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (render_driver == NULL) { /* The log function of the app can call this function while the renderer changes. */
        return EMP_ERROR_NOT_STARTED;
    }
    render_driver->get_info(info);
    return EMP_OK;
}
