/* Windowless mode: a window is only an LVGL display. The testkit supplies the time and the input. */

#include "window_private.h"

#include <emp_internal/memory.h>

#include <stddef.h>
#include <string.h>

static char *clipboard; /* NULL: the clipboard is empty. */

static emp_result_t start(void)
{
    return EMP_OK;
}

static void stop(void)
{
    emp_free(clipboard);
    clipboard = NULL;
}

static emp_result_t open_window(emp_window_t *window, const emp_window_desc_t *desc, emp_window_size_t *size)
{
    window->windowless_x = desc->has_position ? desc->x : 0;
    window->windowless_y = desc->has_position ? desc->y : 0;
    /* There is no monitor, thus the pixel order is not known. A test can send EMP_INPUT_PIXEL_ORDER. */
    *size = (emp_window_size_t){
        .width = desc->width,
        .height = desc->height,
        .scale = 1.0f,
        .pixel_order = EMP_SUBPIXEL_OFF,
    };
    return EMP_OK;
}

static void close_window(emp_window_t *window)
{
    (void)window;
}

static emp_result_t set_size(emp_window_t *window, int32_t width, int32_t height)
{
    const float scale = emp_display_scale(window->display);
    return emp_window_resized(window, emp_to_display_pixels(width, scale), emp_to_display_pixels(height, scale));
}

static emp_result_t set_title(emp_window_t *window, const char *title)
{
    (void)window;
    (void)title;
    return EMP_OK;
}

static emp_result_t set_position(emp_window_t *window, int32_t x, int32_t y)
{
    window->windowless_x = x;
    window->windowless_y = y;
    return EMP_OK;
}

static emp_result_t get_position(const emp_window_t *window, int32_t *x, int32_t *y)
{
    *x = window->windowless_x;
    *y = window->windowless_y;
    return EMP_OK;
}

static emp_result_t handle_events(uint32_t max_wait_ms)
{
    /* The testkit sends its events directly to emp_window_input, thus no event can wait. */
    (void)max_wait_ms;
    return EMP_OK;
}

static void wake(void)
{
    /* handle_events does not wait. */
}

static emp_result_t set_clipboard(const char *text)
{
    const size_t size = strlen(text) + 1U;
    char *copy = emp_alloc(size);
    if (copy == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    (void)memcpy(copy, text, size);
    emp_free(clipboard);
    clipboard = copy;
    return EMP_OK;
}

static emp_result_t read_clipboard(char *buffer, size_t size, size_t *length)
{
    return emp_copy_clipboard_text(clipboard != NULL ? clipboard : "", buffer, size, length);
}

/* The refresh timer of LVGL draws each 33 ms, and it can run before the timers that change the widgets. A test must see
 * all changes after each step, thus this function draws them. */
static void draw_changes(void)
{
    for (lv_display_t *display = lv_display_get_next(NULL); display != NULL; display = lv_display_get_next(display)) {
        if (!lv_timer_get_paused(lv_display_get_refr_timer(display))) { /* LVGL pauses the timer if nothing changed. */
            lv_refr_now(display);
        }
    }
}

const emp_window_system_t emp_windowless_system = {
    .start = start,
    .stop = stop,
    .open = open_window,
    .close = close_window,
    .set_size = set_size,
    .set_title = set_title,
    .set_position = set_position,
    .get_position = get_position,
    .handle_events = handle_events,
    .wake = wake,
    .set_clipboard = set_clipboard,
    .read_clipboard = read_clipboard,
    .draw = draw_changes,
    .visible = false,
};
