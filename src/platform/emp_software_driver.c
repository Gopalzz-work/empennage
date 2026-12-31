/* The LVGL software renderer. LVGL draws the changed areas into one image of the full display (direct mode), thus the
 * image always contains the complete last frame. */

#include "window_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/render_driver.h>
#include <empennage/limits.h>

/* The image of one display. LVGL has its own description of the image, but later versions of LVGL hide it. */
typedef struct display_image {
    lv_display_t *display; /* NULL: this place is free. */
    emp_window_t *window;  /* NULL in windowless mode */
    uint8_t *pixels;       /* 4 bytes for each pixel, without padding between the rows */
    uint32_t width;
    uint32_t height;
    int32_t first_row; /* The rows that changed and that the window did not show. If there are none, first_row > last_row. */
    int32_t last_row;
} display_image_t;

static display_image_t images[EMP_WINDOWS_MAX];
static emp_result_t frame_error; /* A window has no memory for its new size. emp_run returns the error one time. */

static emp_result_t start(const emp_config_t *config)
{
    (void)config;
    return EMP_OK;
}

static void stop(void)
{
    frame_error = EMP_OK;
}

/* For NULL, it returns a free place. */
static display_image_t *find_image(const lv_display_t *display)
{
    for (size_t i = 0; i < EMP_WINDOWS_MAX; i++) {
        if (images[i].display == display) {
            return &images[i];
        }
    }
    return NULL;
}

static void forget_rows(display_image_t *image)
{
    image->first_row = INT32_MAX;
    image->last_row = -1;
}

/* Replaces the pixels with pixels for the size of the display. After an error, the old pixels stay. */
static emp_result_t make_pixels(display_image_t *image)
{
    lv_display_t *display = image->display;
    const uint32_t width = (uint32_t)lv_display_get_horizontal_resolution(display);
    const uint32_t height = (uint32_t)lv_display_get_vertical_resolution(display);
    const uint32_t row_size = width * 4U;
    uint8_t *pixels = emp_alloc_zeroed(height, row_size);
    if (pixels == NULL) {
        emp_log(EMP_LOG_ERROR, "There is no memory for an image of %u x %u pixels.", (unsigned int)width,
                (unsigned int)height);
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_display_set_buffers_with_stride(display, pixels, NULL, row_size * height, row_size,
                                       LV_DISPLAY_RENDER_MODE_DIRECT);
    emp_free(image->pixels);
    image->pixels = pixels;
    image->width = width;
    image->height = height;
    forget_rows(image); /* LVGL draws all rows of the new size. */
    return EMP_OK;
}

/* LVGL sends the event also for a new scale. The image then stays. Without memory for the new size, the display keeps the
 * size of its image, because LVGL has no public function that stops the drawing of a display and starts it again. */
static void change_size(lv_event_t *event)
{
    display_image_t *image = lv_event_get_user_data(event);
    if (image->width != (uint32_t)lv_display_get_horizontal_resolution(image->display) ||
        image->height != (uint32_t)lv_display_get_vertical_resolution(image->display)) {
        const emp_result_t result = make_pixels(image);
        if (result != EMP_OK) {
            frame_error = result;
            lv_display_set_resolution(image->display, (int32_t)image->width, (int32_t)image->height);
        }
    }
}

static void show_rows(display_image_t *image)
{
    const emp_software_image_t source = {
        .pixels = image->pixels, .width = (int32_t)image->width, .height = (int32_t)image->height};
    if (emp_sdl_show_rows(image->window, &source, image->first_row, image->last_row)) {
        forget_rows(image);
    }
}

void emp_software_show_again(const emp_window_t *window)
{
    for (size_t i = 0; i < EMP_WINDOWS_MAX; i++) {
        if (images[i].window == window && images[i].first_row <= images[i].last_row) {
            show_rows(&images[i]);
        }
    }
}

/* LVGL calls it for each changed area of a frame. */
static void flush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
    (void)pixels;
    display_image_t *image = find_image(display);
    if (image->window != NULL) {
        image->first_row = area->y1 < image->first_row ? area->y1 : image->first_row;
        image->last_row = area->y2 > image->last_row ? area->y2 : image->last_row;
        if (lv_display_flush_is_last(display)) {
            show_rows(image);
        }
    }
    lv_display_flush_ready(display);
}

static emp_result_t add_display(lv_display_t *display, emp_window_t *window)
{
    display_image_t *image = find_image(NULL);
    if (image == NULL) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    lv_display_set_color_format(display, LV_COLOR_FORMAT_XRGB8888);
    lv_display_set_flush_cb(display, flush);
    if (lv_display_add_event_cb(display, change_size, LV_EVENT_RESOLUTION_CHANGED, image) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    image->display = display;
    image->window = window;
    const emp_result_t result = make_pixels(image);
    if (result != EMP_OK) {
        *image = (display_image_t){0};
    }
    return result;
}

static void remove_display(lv_display_t *display)
{
    display_image_t *image = display != NULL ? find_image(display) : NULL;
    if (image != NULL) {
        emp_free(image->pixels);
        *image = (display_image_t){0};
    }
}

static emp_result_t read_frame(lv_display_t *display, uint8_t *pixels, size_t size)
{
    const display_image_t *image = display != NULL ? find_image(display) : NULL;
    if (image == NULL || size != (size_t)image->width * image->height * 4U) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    for (size_t i = 0; i < size; i += 4U) {
        /* XRGB8888 of LVGL has the byte order blue, green, red, unused. */
        pixels[i] = image->pixels[i + 2U];
        pixels[i + 1U] = image->pixels[i + 1U];
        pixels[i + 2U] = image->pixels[i];
        pixels[i + 3U] = 255;
    }
    return EMP_OK;
}

static emp_result_t simulate_reset(void)
{
    return EMP_ERROR_NOT_SUPPORTED;
}

static emp_result_t check(void)
{
    const emp_result_t error = frame_error;
    frame_error = EMP_OK;
    return error;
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
    .check = check,
    .get_info = get_info,
};
