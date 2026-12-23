/* The Vulkan renderer. LVGL calculates the changed areas (direct mode), and the image of each display stays on the GPU. */

#include "draw_private.h"

#include <emp_internal/vulkan_driver.h>
#include <emp_internal/vulkan_surface.h>
#include <empennage/limits.h>

enum {
    AREAS_MAX = 32,   /* LVGL has the same limit for the changed areas of a frame. */
    /* If the system has no image for a window yet, the app tries again. */
    FAST_RETRY_TIME = 4,  /* milliseconds. A slow window shows its image soon. */
    FAST_RETRIES = 25,
    SLOW_RETRY_TIME = 250 /* milliseconds, after the fast retries. The user probably does not see the window. */
};

typedef struct display {
    lv_display_t *display; /* NULL: this place is free. */
    emp_gpu_target_t *target;
    emp_draw_frame_t frame;
    bool in_frame;
    emp_result_t result; /* the result of the last frame */
    VkRect2D changed[AREAS_MAX];
    uint32_t changed_count;
    uint32_t retries;  /* since the window shows an older image */
    lv_timer_t *retry; /* It runs only while the window shows an older image. NULL: the display has no window. */
} display_t;

static display_t displays[EMP_WINDOWS_MAX];

/* For NULL, it returns a free place. */
static display_t *find_display(const lv_display_t *display)
{
    for (size_t i = 0; i < EMP_WINDOWS_MAX; i++) {
        if (displays[i].display == display) {
            return &displays[i];
        }
    }
    return NULL;
}

/* --- Start and stop --- */

static void stop(void)
{
    emp_draw_texture_pool_stop();
    emp_draw_blur_stop();
    emp_draw_images_stop();
    emp_draw_text_stop();
    emp_draw_lines_stop();
    emp_draw_boxes_stop();
    emp_gpu_stop();
}

static emp_result_t start(const emp_config_t *config)
{
    emp_result_t result = emp_gpu_start(config);
    if (result != EMP_OK) {
        return result;
    }
    result = emp_draw_batch_start();
    if (result == EMP_OK) {
        result = emp_draw_boxes_start();
    }
    if (result == EMP_OK) {
        result = emp_draw_lines_start();
    }
    if (result == EMP_OK) {
        result = emp_draw_images_start();
    }
    if (result == EMP_OK) {
        result = emp_draw_blur_start();
    }
    if (result == EMP_OK) {
        result = emp_draw_text_start();
    }
    if (result == EMP_OK) {
        /* LVGL has no function that removes a draw unit, thus this step is the last one. */
        result = emp_draw_unit_start();
    }
    if (result != EMP_OK) {
        stop();
    }
    return result;
}

/* --- Frames --- */

VkRect2D emp_draw_area(const lv_area_t *area)
{
    return (VkRect2D){
        .offset = {area->x1, area->y1},
        .extent = {(uint32_t)lv_area_get_width(area), (uint32_t)lv_area_get_height(area)},
    };
}

/* If no display uses the old order now, its glyph images only take the space of others. */
static void set_pixel_order(display_t *state, emp_subpixel_t order)
{
    const emp_subpixel_t old_order = state->frame.pixel_order;
    state->frame.pixel_order = order;
    bool is_used = false;
    for (size_t i = 0; i < EMP_WINDOWS_MAX; i++) {
        is_used = is_used || (displays[i].display != NULL && displays[i].frame.pixel_order == old_order);
    }
    if (!is_used) {
        emp_draw_text_forget_order(old_order);
    }
}

/* A failed frame returns the same error until its end. */
static emp_result_t begin_frame(display_t *state)
{
    if (state->in_frame) {
        return state->result;
    }
    state->in_frame = true;
    state->changed_count = 0;
    state->frame.in_pass = false;
    set_pixel_order(state, emp_display_pixel_order(state->display));
    const uint32_t width = (uint32_t)lv_display_get_horizontal_resolution(state->display);
    const uint32_t height = (uint32_t)lv_display_get_vertical_resolution(state->display);
    state->result = emp_gpu_frame_begin(state->target, width, height, &state->frame.gpu);
    /* If the content is lost, the display is new or has a new size. LVGL then draws all of it. */
    return state->result;
}

static bool is_equal(const emp_draw_surface_t *a, const emp_draw_surface_t *b)
{
    return a->texture == b->texture && a->area.offset.x == b->area.offset.x && a->area.offset.y == b->area.offset.y &&
           a->area.extent.width == b->area.extent.width && a->area.extent.height == b->area.extent.height;
}

emp_draw_frame_t *emp_draw_frame(const lv_layer_t *layer)
{
    display_t *state = layer->display != NULL ? find_display(layer->display) : NULL;
    if (state == NULL || begin_frame(state) != EMP_OK) {
        return NULL;
    }
    emp_draw_frame_t *frame = &state->frame;
    emp_draw_surface_t surface = {
        .width = (uint32_t)lv_display_get_horizontal_resolution(state->display),
        .height = (uint32_t)lv_display_get_vertical_resolution(state->display),
        .area = emp_draw_area(&layer->phy_clip_area),
    };
    bool is_new = false;
    if (layer->parent != NULL && !emp_draw_layer_surface(layer, &surface, &is_new)) {
        return NULL;
    }
    if (is_new || !frame->in_pass || !is_equal(&frame->surface, &surface)) {
        emp_draw_pass_end(frame);
        emp_draw_pass_begin(frame, &surface, is_new);
    }
    return frame->in_pass ? frame : NULL;
}

/* Starts or stops the tries to show the last image. An idle app thus wakes only if its window is behind. */
static void update_retry(display_t *state)
{
    if (state->retry == NULL) {
        return;
    }
    if (!emp_gpu_target_is_behind(state->target)) {
        state->retries = 0;
        lv_timer_set_period(state->retry, FAST_RETRY_TIME);
        lv_timer_pause(state->retry);
    } else if (lv_timer_get_paused(state->retry)) {
        lv_timer_reset(state->retry);
        lv_timer_resume(state->retry);
    } else if (state->retries == FAST_RETRIES) {
        lv_timer_set_period(state->retry, SLOW_RETRY_TIME);
    }
}

static void show_again(lv_timer_t *timer)
{
    display_t *state = lv_timer_get_user_data(timer);
    state->retries++;
    const emp_result_t result = emp_gpu_target_show(state->target);
    if (result != EMP_OK) { /* A success does not correct an error of the frame before it. */
        state->result = result;
    }
    update_retry(state);
}

/* LVGL calls it at the end of each changed area. */
static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    (void)pixels;
    display_t *state = find_display(display);
    emp_draw_pass_end(&state->frame);
    if (state->changed_count < AREAS_MAX) {
        state->changed[state->changed_count] = emp_draw_area(area);
        state->changed_count++;
    }
    if (lv_display_flush_is_last(display)) {
        emp_draw_batch_end();
        emp_draw_text_end();
        emp_draw_image_store_end();
        emp_draw_texture_pool_end();
        /* A frame that did not begin has no command buffer. */
        if (state->in_frame && state->frame.gpu.commands != NULL) {
            const emp_result_t result = emp_gpu_frame_end(&state->frame.gpu, state->changed, state->changed_count);
            state->result = state->result == EMP_OK ? result : state->result;
        }
        state->in_frame = false;
        update_retry(state);
    }
    lv_display_flush_ready(display);
}

/* --- Displays --- */

/* LVGL needs the address and the size of an image, but only its software renderer uses the pixels. The drivers of LVGL
 * for OpenGL do the same. */
static void set_size(lv_display_t *display)
{
    static uint32_t no_pixels;
    const uint32_t width = (uint32_t)lv_display_get_horizontal_resolution(display);
    const uint32_t height = (uint32_t)lv_display_get_vertical_resolution(display);
    lv_display_set_buffers(display, &no_pixels, NULL, width * height * 4U, LV_DISPLAY_RENDER_MODE_DIRECT);
}

static void change_size(lv_event_t *event)
{
    set_size(lv_event_get_target(event));
}

static emp_result_t add_display(lv_display_t *display, emp_window_t *window)
{
    display_t *state = find_display(NULL);
    if (state == NULL) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    emp_gpu_target_t *target = NULL;
    const emp_result_t result = emp_gpu_target_create(window, &target);
    if (result != EMP_OK) {
        return result;
    }
    lv_timer_t *retry = window != NULL ? lv_timer_create(show_again, FAST_RETRY_TIME, state) : NULL;
    if ((window != NULL && retry == NULL) ||
        lv_display_add_event_cb(display, change_size, LV_EVENT_RESOLUTION_CHANGED, NULL) == NULL) {
        lv_timer_delete(retry);
        emp_gpu_target_destroy(target);
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    *state = (display_t){.display = display, .target = target, .retry = retry};
    update_retry(state);
    lv_display_set_color_format(display, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_flush_cb(display, flush);
    set_size(display);
    return EMP_OK;
}

static void remove_display(lv_display_t *display)
{
    display_t *state = display != NULL ? find_display(display) : NULL;
    if (state != NULL) {
        set_pixel_order(state, EMP_SUBPIXEL_OFF);
        if (state->retry != NULL) {
            lv_timer_delete(state->retry);
        }
        emp_gpu_target_destroy(state->target);
        *state = (display_t){0};
    }
}

static emp_result_t read_frame(lv_display_t *display, uint8_t *pixels, size_t size)
{
    const display_t *state = display != NULL ? find_display(display) : NULL;
    if (state == NULL) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return state->result == EMP_OK ? emp_gpu_target_read(state->target, pixels, size) : state->result;
}

static emp_result_t simulate_reset(void)
{
    return EMP_ERROR_NOT_SUPPORTED;
}

static void get_info(emp_renderer_info_t *info)
{
    emp_gpu_get_info(info);
}

const emp_render_driver_t emp_vulkan_driver = {
    .start = start,
    .stop = stop,
    .add_display = add_display,
    .remove_display = remove_display,
    .read_frame = read_frame,
    .simulate_reset = simulate_reset,
    .get_info = get_info,
};
