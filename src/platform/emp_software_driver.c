/* The LVGL software renderer. LVGL draws the changed areas into one image of the full display (direct mode), thus the
 * image always contains the complete last frame. */

#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/render_driver.h>

static emp_result_t start(const emp_config_t *config)
{
    (void)config;
    return EMP_OK;
}

static void stop(void)
{
}

/* Without an image, LVGL draws nothing. */
static void release_image(lv_display_t *display)
{
    lv_draw_buf_t *image = lv_display_get_buf_active(display);
    if (image != NULL) {
        emp_free(image->data);
        image->data = NULL;
        image->data_size = 0;
    }
}

/* Replaces the image with an image for the size of the display. */
static emp_result_t make_image(lv_display_t *display)
{
    const uint32_t width = (uint32_t)lv_display_get_horizontal_resolution(display);
    const uint32_t height = (uint32_t)lv_display_get_vertical_resolution(display);
    const uint32_t size = lv_draw_buf_width_to_stride(width, lv_display_get_color_format(display)) * height;
    release_image(display);
    void *pixels = emp_alloc_zeroed(1, size);
    if (pixels == NULL) {
        emp_log(EMP_LOG_ERROR, "There is no memory for an image of %u x %u pixels.", (unsigned int)width,
                (unsigned int)height);
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_display_set_buffers(display, pixels, NULL, size, LV_DISPLAY_RENDER_MODE_DIRECT);
    return EMP_OK;
}

/* LVGL sends the event also for a new scale. The image then stays. */
static void change_size(lv_event_t *event)
{
    lv_display_t *display = lv_event_get_target(event);
    const lv_draw_buf_t *image = lv_display_get_buf_active(display);
    if (image->data == NULL || (int32_t)image->header.w != lv_display_get_horizontal_resolution(display) ||
        (int32_t)image->header.h != lv_display_get_vertical_resolution(display)) {
        (void)make_image(display); /* The log contains the error, and read_frame returns one. */
    }
}

static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    (void)area;
    (void)pixels;
    lv_display_flush_ready(display);
}

static emp_result_t add_display(lv_display_t *display, emp_window_t *window)
{
    if (window != NULL) {
        return EMP_ERROR_NOT_SUPPORTED;
    }
    lv_display_set_color_format(display, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_flush_cb(display, flush);
    if (lv_display_add_event_cb(display, change_size, LV_EVENT_RESOLUTION_CHANGED, NULL) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    return make_image(display);
}

static void remove_display(lv_display_t *display)
{
    release_image(display);
}

static emp_result_t read_frame(lv_display_t *display, uint8_t *pixels, size_t size)
{
    const lv_draw_buf_t *image = lv_display_get_buf_active(display);
    if (image == NULL || image->data == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    const size_t width = image->header.w;
    const size_t height = image->header.h;
    if (size != width * height * 4U) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    for (size_t y = 0; y < height; y++) {
        const uint8_t *source = image->data + y * image->header.stride;
        uint8_t *target = pixels + y * width * 4U;
        for (size_t x = 0; x < width; x++) {
            /* XRGB8888 of LVGL has the byte order blue, green, red, unused. */
            target[x * 4U] = source[x * 4U + 2U];
            target[x * 4U + 1U] = source[x * 4U + 1U];
            target[x * 4U + 2U] = source[x * 4U];
            target[x * 4U + 3U] = 255;
        }
    }
    return EMP_OK;
}

static emp_result_t simulate_reset(void)
{
    return EMP_ERROR_NOT_SUPPORTED;
}

static void get_info(emp_renderer_info_t *info)
{
    *info = (emp_renderer_info_t){.renderer = EMP_RENDERER_SOFTWARE};
}

const emp_render_driver_t emp_software_driver = {
    .start = start,
    .stop = stop,
    .add_display = add_display,
    .remove_display = remove_display,
    .read_frame = read_frame,
    .simulate_reset = simulate_reset,
    .get_info = get_info,
};
