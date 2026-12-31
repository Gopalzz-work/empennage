/* The windowless app, its windows and its fake clock. */

#include "test_app_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/platform.h>
#include <emp_internal/render_driver.h>
#include <emp_internal/system.h>
#include <emp_internal/vulkan_surface.h>
#include <empennage/display.h>
#include <empennage/testkit.h>

#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

enum {
    FRAME_TIME = 10,     /* milliseconds */
    START_TIME = 10000   /* At a time near 0, LVGL can see the first click as a double click. */
};

static bool started;
static emp_window_t *first_window;
static emp_window_t *selected_window;
static uint32_t now;
static uint32_t frame_count;

static uint32_t fake_time(void)
{
    return now;
}

static void check_renderer(emp_log_level_t level, const char *message, void *user_data)
{
    (void)level;
    (void)user_data;
    if (strncmp(message, EMP_VALIDATION_PREFIX, sizeof(EMP_VALIDATION_PREFIX) - 1U) == 0 ||
        strncmp(message, EMP_UNSUPPORTED_PREFIX, sizeof(EMP_UNSUPPORTED_PREFIX) - 1U) == 0) {
        emp_check(false, message);
    }
}

/* --- Frame counter --- */

static void count_frame(lv_event_t *event)
{
    (void)event;
    frame_count++;
}

/* Counts the frames of all displays, also of those that the test made after the start. */
static emp_result_t watch_displays(void)
{
    for (lv_display_t *display = lv_display_get_next(NULL); display != NULL; display = lv_display_get_next(display)) {
        bool is_watched = false;
        const uint32_t event_count = lv_display_get_event_count(display);
        for (uint32_t i = 0; i < event_count && !is_watched; i++) {
            is_watched = lv_event_dsc_get_cb(lv_display_get_event_dsc(display, i)) == count_frame;
        }
        if (!is_watched && lv_display_add_event_cb(display, count_frame, LV_EVENT_RENDER_READY, NULL) == NULL) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
    }
    return EMP_OK;
}

uint32_t emp_test_frame_count(void)
{
    return frame_count;
}

/* --- Start and stop --- */

/* Writes the configuration of the renderer. The environment selects it if the test does not. */
static emp_result_t select_renderer(emp_config_t *config)
{
    if (config->renderer == EMP_RENDERER_AUTO) {
        const char *name = getenv("EMP_TEST_RENDERER");
        if (name == NULL || name[0] == '\0' || strcmp(name, "software") == 0) {
            config->renderer = EMP_RENDERER_SOFTWARE;
        } else if (strcmp(name, "vulkan") == 0) {
            config->renderer = EMP_RENDERER_VULKAN;
        } else {
            emp_log(EMP_LOG_ERROR, "EMP_TEST_RENDERER must be software or vulkan, not %s.", name);
            return EMP_ERROR_INVALID_ARGUMENT;
        }
    }
    config->vulkan_validation = true;
    return EMP_OK;
}

static emp_result_t open_first_window(const emp_test_desc_t *desc)
{
    lv_tick_set_cb(fake_time);
    const emp_window_desc_t window_desc = {.title = "Test", .width = desc->width, .height = desc->height};
    emp_result_t result = emp_window_open(&window_desc, &first_window);
    selected_window = first_window;
    if (result == EMP_OK && desc->scale != 0.0f) {
        result = emp_test_set_scale(desc->scale);
    }
    return result == EMP_OK ? watch_displays() : result;
}

emp_result_t emp_test_start(const emp_test_desc_t *desc)
{
    if (started) {
        return EMP_ERROR_ALREADY_STARTED;
    }
    const emp_test_desc_t used = desc != NULL ? *desc : (emp_test_desc_t){0};
    emp_config_t config = used.config;
    emp_result_t result = select_renderer(&config);
    if (result != EMP_OK) {
        return result;
    }
    if (!emp_log_watch(check_renderer, NULL)) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    now = START_TIME;
    frame_count = 0;
    emp_system_set_reduced_motion(used.reduced_motion);
    emp_platform_set_windowless(true);
    emp_vulkan_accept_cpu(true); /* The computers of CI have no GPU. */
    result = emp_start(&config);
    if (result != EMP_OK) {
        emp_platform_set_windowless(false);
        emp_vulkan_accept_cpu(false);
        emp_system_set_reduced_motion(false);
        emp_log_unwatch(check_renderer, NULL);
        return result;
    }
    started = true;
    result = open_first_window(&used);
    if (result != EMP_OK) {
        (void)emp_test_stop(); /* The first error is more important. */
    }
    return result;
}

emp_result_t emp_test_stop(void)
{
    if (!started) {
        return EMP_ERROR_NOT_STARTED;
    }
    const emp_result_t result = emp_stop();
    if (result != EMP_OK && result != EMP_ERROR_NOT_STARTED) { /* The test can call emp_stop itself. */
        return result;
    }
    emp_vulkan_accept_cpu(false);
    emp_log_unwatch(check_renderer, NULL);
    started = false;
    first_window = NULL;
    selected_window = NULL;
    return result;
}

/* --- Windows --- */

lv_obj_t *emp_test_screen(void)
{
    return selected_window != NULL ? emp_window_screen(selected_window) : NULL;
}

lv_display_t *emp_test_display(void)
{
    lv_obj_t *screen = emp_test_screen();
    return screen != NULL ? lv_obj_get_display(screen) : NULL;
}

emp_result_t emp_test_send(const emp_input_t *input)
{
    if (!started) {
        return EMP_ERROR_NOT_STARTED;
    }
    /* A new widget has no position until LVGL calculates the layout. A user acts only after that. */
    const lv_obj_t *screen = emp_test_screen();
    if (screen != NULL) {
        lv_obj_update_layout(screen);
    }
    return emp_window_input(selected_window, input);
}

emp_result_t emp_test_select_window(emp_window_t *window)
{
    if (!started) {
        return EMP_ERROR_NOT_STARTED;
    }
    emp_window_t *selection = window != NULL ? window : first_window;
    if (emp_window_screen(selection) == NULL) {
        emp_log(EMP_LOG_ERROR, "emp_test_select_window needs an open window.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    selected_window = selection;
    return EMP_OK;
}

static emp_result_t send_size(float width, float height, float scale)
{
    return emp_test_send(&(emp_input_t){
        .kind = EMP_INPUT_SIZE,
        .x = roundf(width * scale),
        .y = roundf(height * scale),
    });
}

emp_result_t emp_test_resize(int32_t width, int32_t height)
{
    if (width <= 0 || height <= 0) {
        emp_log(EMP_LOG_ERROR, "A window cannot have the size %d x %d.", (int)width, (int)height);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return send_size((float)width, (float)height, emp_display_scale(emp_test_display()));
}

emp_result_t emp_test_set_scale(float scale)
{
    const lv_display_t *display = emp_test_display();
    if (display == NULL) {
        emp_log(EMP_LOG_ERROR, "The selected window is not open.");
        return started ? EMP_ERROR_INVALID_ARGUMENT : EMP_ERROR_NOT_STARTED;
    }
    const float old_scale = emp_display_scale(display);
    const float width = roundf((float)lv_display_get_horizontal_resolution(display) / old_scale);
    const float height = roundf((float)lv_display_get_vertical_resolution(display) / old_scale);
    const emp_result_t result = emp_test_send(&(emp_input_t){.kind = EMP_INPUT_SCALE, .scale = scale});
    return result == EMP_OK ? send_size(width, height, scale) : result;
}

/* --- Time --- */

static emp_result_t run_frame(void)
{
    const emp_result_t result = watch_displays();
    return result == EMP_OK ? emp_platform_step(0) : result;
}

emp_result_t emp_test_run(uint32_t milliseconds)
{
    if (!started || !lv_is_initialized()) { /* A callback can stop the app. */
        return EMP_ERROR_NOT_STARTED;
    }
    uint32_t rest = milliseconds;
    emp_result_t result = EMP_OK;
    do {
        const uint32_t time_step = rest < FRAME_TIME ? rest : FRAME_TIME;
        now += time_step;
        rest -= time_step;
        result = run_frame();
    } while (rest > 0U && result == EMP_OK && lv_is_initialized());
    return result;
}

/* --- Other results --- */

uint64_t emp_test_allocation_count(void)
{
    return emp_allocation_count();
}

uint64_t emp_test_own_allocation_count(void)
{
    return emp_own_allocation_count();
}

emp_result_t emp_test_reset_gpu(void)
{
    return started ? emp_platform_renderer()->simulate_reset() : EMP_ERROR_NOT_STARTED;
}
