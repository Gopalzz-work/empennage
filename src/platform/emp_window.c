#include "focus_private.h"
#include "window_private.h"

#include <emp_internal/core.h>
#include <emp_internal/log.h>
#include <emp_internal/platform.h>
#include <emp_internal/system.h>
#include <emp_internal/vulkan_surface.h>
#include <empennage/limits.h>

#include <math.h>
#include <stddef.h>

enum {
    DEFAULT_WIDTH = 800,
    DEFAULT_HEIGHT = 600,
    SIZE_MAX_PIXELS = 16384, /* The largest image of most GPUs. The size of an image in bytes is then below 2^31. */
    POSITION_MAX = 1000000   /* Far outside of all monitors. SDL3 gives larger numbers a special meaning. */
};

static emp_window_t windows[EMP_WINDOWS_MAX];
static unsigned int callback_depth;
static bool stopping; /* All windows close, and no new window can open. */
static void (*requested_stop)(void); /* Runs after the last callback. NULL: no callback called emp_stop. */
static emp_display_setup_fn_t display_setup;
static emp_renderer_fallback_fn_t renderer_fallback;

void emp_platform_set_display_setup(emp_display_setup_fn_t setup)
{
    display_setup = setup;
}

void emp_platform_set_renderer_fallback(emp_renderer_fallback_fn_t fallback)
{
    renderer_fallback = fallback;
}

bool emp_window_is_open(const emp_window_t *window)
{
    for (size_t i = 0; i < EMP_WINDOWS_MAX; i++) {
        if (&windows[i] == window) {
            return window->display != NULL;
        }
    }
    return false;
}

bool emp_windows_any_open(void)
{
    for (size_t i = 0; i < EMP_WINDOWS_MAX; i++) {
        if (windows[i].display != NULL) {
            return true;
        }
    }
    return false;
}

/* The app cannot use a window after it closed the window. */
static emp_result_t check_window(const emp_window_t *window)
{
    const emp_result_t result = emp_check_ui_call();
    if (result != EMP_OK) {
        return result;
    }
    if (!emp_window_is_open(window) || window->closing) {
        emp_log(EMP_LOG_ERROR, "The window is not open.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return EMP_OK;
}

/* For NULL, it returns a free place. */
static emp_window_t *find_window(const lv_display_t *display)
{
    for (size_t i = 0; i < EMP_WINDOWS_MAX; i++) {
        if (windows[i].display == display) {
            return &windows[i];
        }
    }
    return NULL;
}

emp_window_t *emp_window_of_display(const lv_display_t *display)
{
    return display != NULL ? find_window(display) : NULL;
}

int32_t emp_to_display_pixels(int32_t length, float scale)
{
    const float pixels = roundf((float)length * scale);
    if (pixels >= (float)INT32_MAX) {
        return INT32_MAX;
    }
    return pixels >= 1.0f ? (int32_t)pixels : 1;
}

static bool is_valid_size(int32_t width, int32_t height)
{
    if (width > 0 && height > 0 && width <= SIZE_MAX_PIXELS && height <= SIZE_MAX_PIXELS) {
        return true;
    }
    emp_log(EMP_LOG_ERROR, "A window cannot have the size %d x %d.", (int)width, (int)height);
    return false;
}

static bool is_valid_position(int32_t x, int32_t y)
{
    if (x >= -POSITION_MAX && x <= POSITION_MAX && y >= -POSITION_MAX && y <= POSITION_MAX) {
        return true;
    }
    emp_log(EMP_LOG_ERROR, "A window cannot have the position %d, %d.", (int)x, (int)y);
    return false;
}

/* Animations run for the window with the shortest period. */
static void update_animation_period(void)
{
    uint32_t period = 0;
    for (size_t i = 0; i < EMP_WINDOWS_MAX; i++) {
        const uint32_t window_period = windows[i].display != NULL ? windows[i].frame_period : 0U;
        if (window_period != 0U && (period == 0U || window_period < period)) {
            period = window_period;
        }
    }
    emp_system_set_frame_period(period); /* for the transitions of the style module */
    lv_timer_t *timer = lv_anim_get_timer(); /* NULL: the app selected the vsync mode of LVGL. */
    if (period != 0U && timer != NULL) {
        lv_timer_set_period(timer, period);
    }
}

void emp_window_set_frame_period(emp_window_t *window, uint32_t milliseconds)
{
    if (milliseconds == 0U || milliseconds == window->frame_period) {
        return;
    }
    window->frame_period = milliseconds;
    lv_timer_set_period(lv_display_get_refr_timer(window->display), milliseconds);
    /* LVGL also moves a list below a finger with this timer. */
    lv_timer_set_period(lv_indev_get_read_timer(window->pointer.device), milliseconds);
    update_animation_period();
}

/* Deletes the display and all that belongs to it. */
static void delete_window(emp_window_t *window)
{
    const emp_window_system_t *system = emp_platform_window_system();
    emp_window_input_stop(window);
    emp_platform_renderer()->remove_display(window->display);
    lv_display_delete(window->display);
    system->close(window);
    *window = (emp_window_t){0};
    update_animation_period();
}

/* Makes the display of a window that the system opened already. */
static emp_result_t make_display(emp_window_t *window, const emp_window_size_t *size)
{
    lv_display_t *display = lv_display_create(size->width, size->height);
    if (display == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    const emp_render_driver_t *renderer = emp_platform_renderer();
    emp_result_t result = emp_display_set_scale(display, size->scale);
    if (result == EMP_OK) {
        result = renderer->add_display(display, emp_platform_window_system()->visible ? window : NULL);
    }
    if (result != EMP_OK) {
        lv_display_delete(display);
        return result;
    }
    if (emp_platform_window_system()->draw != NULL) {
        /* The window system draws. The refresh timer only shows if there are changes, thus it must not run itself. */
        lv_timer_set_period(lv_display_get_refr_timer(display), UINT32_MAX);
    }
    window->display = display;
    result = emp_window_input_start(window);
    if (result != EMP_OK) {
        renderer->remove_display(display);
        lv_display_delete(display);
        window->display = NULL;
        return result;
    }
    if (display_setup != NULL) {
        display_setup(display);
    }
    emp_window_set_frame_period(window, size->frame_period);
    window->pixel_order = size->pixel_order;
    return EMP_OK;
}

static emp_result_t open_window(emp_window_t *window, const emp_window_desc_t *desc)
{
    const emp_window_system_t *system = emp_platform_window_system();
    emp_window_size_t size;
    emp_result_t result = system->open(window, desc, &size);
    if (result != EMP_OK) {
        return result;
    }
    result = is_valid_size(size.width, size.height) ? make_display(window, &size) : EMP_ERROR_INVALID_ARGUMENT;
    if (result != EMP_OK) {
        system->close(window);
    }
    return result;
}

/* If the renderer cannot show the window, a different renderer replaces it and opens the window again. All windows use the
 * same renderer, thus it can change only if none is open. */
static emp_result_t open_with_fallback(emp_window_t *window, const emp_window_desc_t *desc)
{
    const emp_renderer_fallback_fn_t fallback = emp_windows_any_open() ? NULL : renderer_fallback;
    emp_log_set_fallback(fallback != NULL);
    const emp_result_t result = open_window(window, desc);
    emp_log_set_fallback(false);
    if (result == EMP_OK || fallback == NULL) {
        return result;
    }
    if (result == EMP_ERROR_NOT_SUPPORTED || result == EMP_ERROR_GPU) {
        renderer_fallback = NULL;
        return fallback(result) == EMP_OK ? open_window(window, desc) : result;
    }
    emp_log(EMP_LOG_ERROR, "The window did not open: %s.", emp_result_text(result));
    return result;
}

emp_result_t emp_window_open(const emp_window_desc_t *desc, emp_window_t **window)
{
    const emp_result_t check = emp_check_ui_call();
    if (check != EMP_OK) {
        return check;
    }
    if (window == NULL) {
        emp_log(EMP_LOG_ERROR, "emp_window_open needs a place for the window.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    *window = NULL;
    if (stopping || requested_stop != NULL) {
        return EMP_ERROR_NOT_STARTED;
    }
    if (emp_platform_window_system() == NULL || emp_platform_renderer() == NULL) {
        return EMP_ERROR_NOT_SUPPORTED;
    }
    emp_window_desc_t used = desc != NULL ? *desc : (emp_window_desc_t){0};
    used.width = used.width != 0 ? used.width : DEFAULT_WIDTH;
    used.height = used.height != 0 ? used.height : DEFAULT_HEIGHT;
    if (!is_valid_size(used.width, used.height) || (used.has_position && !is_valid_position(used.x, used.y))) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    emp_window_t *place = find_window(NULL);
    if (place == NULL) {
        emp_log(EMP_LOG_ERROR, "An app cannot have more than %d windows.", EMP_WINDOWS_MAX);
        return EMP_ERROR_LIMIT_REACHED;
    }
    *place = (emp_window_t){
        .present_mode = used.present_mode,
        .min_width = used.min_width,
        .min_height = used.min_height,
        .on_close = used.on_close,
        .user_data = used.user_data,
    };
    const emp_result_t result = open_with_fallback(place, &used);
    if (result != EMP_OK) {
        *place = (emp_window_t){0};
        return result;
    }
    *window = place;
    return EMP_OK;
}

emp_result_t emp_window_close(emp_window_t *window)
{
    const emp_result_t result = check_window(window);
    if (result != EMP_OK) {
        return result;
    }
    emp_windows_begin_callbacks();
    window->closing = true;
    emp_windows_end_callbacks();
    return EMP_OK;
}

/* The widgets of a window run callbacks when LVGL deletes them. Such a callback can close more windows, thus one round is
 * not always sufficient. If a round opens new windows again and again, the rest closes in the next step. */
static void delete_closing_windows(void)
{
    bool deleted = true;
    for (int round = 0; round < EMP_WINDOWS_MAX && deleted; round++) {
        deleted = false;
        for (size_t i = 0; i < EMP_WINDOWS_MAX; i++) {
            if (windows[i].closing) {
                delete_window(&windows[i]);
                deleted = true;
            }
        }
    }
}

void emp_windows_begin_callbacks(void)
{
    callback_depth++;
}

bool emp_windows_run_callbacks(void)
{
    return callback_depth > 0U;
}

void emp_windows_end_callbacks(void)
{
    if (callback_depth == 1U) {
        delete_closing_windows(); /* The depth stays 1, thus a callback cannot delete a window inside of this call. */
        emp_focus_end_callbacks();
    }
    callback_depth--;
    if (callback_depth == 0U && requested_stop != NULL) {
        void (*const stop)(void) = requested_stop;
        requested_stop = NULL;
        stop();
    }
}

void emp_windows_leave_callbacks(void)
{
    callback_depth--;
}

bool emp_windows_stop_later(void (*stop)(void))
{
    requested_stop = callback_depth > 0U ? stop : NULL;
    return requested_stop != NULL;
}

bool emp_windows_end_waits(void)
{
    bool waits = requested_stop != NULL;
    for (size_t i = 0; i < EMP_WINDOWS_MAX && !waits; i++) {
        waits = windows[i].closing;
    }
    return waits;
}

void emp_windows_close_all(void)
{
    stopping = true;
    callback_depth = 1;
    for (size_t i = 0; i < EMP_WINDOWS_MAX; i++) {
        windows[i].closing = windows[i].display != NULL;
    }
    delete_closing_windows();
    callback_depth = 0;
    stopping = false;
}

lv_obj_t *emp_window_screen(const emp_window_t *window)
{
    if (emp_check_ui_call() != EMP_OK || !emp_window_is_open(window) || window->closing) {
        return NULL;
    }
    return lv_display_get_screen_active(window->display);
}

emp_result_t emp_window_resized(emp_window_t *window, int32_t width, int32_t height)
{
    if (width == 0 || height == 0) {
        return EMP_OK;
    }
    if (!is_valid_size(width, height)) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    lv_display_set_resolution(window->display, width, height);
    return EMP_OK;
}

emp_result_t emp_window_set_size(emp_window_t *window, int32_t width, int32_t height)
{
    const emp_result_t result = check_window(window);
    if (result != EMP_OK) {
        return result;
    }
    if (!is_valid_size(width, height)) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return emp_platform_window_system()->set_size(window, width, height);
}

emp_result_t emp_window_set_title(emp_window_t *window, const char *title)
{
    const emp_result_t result = check_window(window);
    if (result != EMP_OK) {
        return result;
    }
    return emp_platform_window_system()->set_title(window, title != NULL ? title : "");
}

emp_result_t emp_window_set_position(emp_window_t *window, int32_t x, int32_t y)
{
    const emp_result_t result = check_window(window);
    if (result != EMP_OK) {
        return result;
    }
    if (!is_valid_position(x, y)) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return emp_platform_window_system()->set_position(window, x, y);
}

emp_result_t emp_window_position(const emp_window_t *window, int32_t *x, int32_t *y)
{
    const emp_result_t result = check_window(window);
    if (result != EMP_OK) {
        return result;
    }
    if (x == NULL || y == NULL) {
        emp_log(EMP_LOG_ERROR, "emp_window_position needs a place for x and for y.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return emp_platform_window_system()->get_position(window, x, y);
}

emp_present_mode_t emp_window_present_mode(const emp_window_t *window)
{
    return window->present_mode;
}

emp_result_t emp_window_set_pixel_order(emp_window_t *window, emp_subpixel_t order)
{
    if (order != EMP_SUBPIXEL_OFF && order != EMP_SUBPIXEL_RGB && order != EMP_SUBPIXEL_BGR) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    const emp_subpixel_t old_order = emp_display_pixel_order(window->display);
    window->pixel_order = order;
    if (emp_display_pixel_order(window->display) != old_order) {
        /* The active screen fills the window. After a failure, there is no visible widget. */
        (void)lv_obj_invalidate(lv_display_get_screen_active(window->display));
    }
    return EMP_OK;
}

emp_subpixel_t emp_display_pixel_order(const lv_display_t *display)
{
    const emp_subpixel_t selected = emp_platform_subpixel_text();
    if (selected != EMP_SUBPIXEL_AUTO) {
        return selected;
    }
    const emp_window_t *window = emp_window_of_display(display);
    return window != NULL ? window->pixel_order : EMP_SUBPIXEL_OFF;
}
