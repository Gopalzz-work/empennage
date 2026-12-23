/* Reads images with the decoders of LVGL. This file includes a private header of LVGL (ADR-0003), and it uses a flag that LVGL
 * removed after version 9.6.1. Thus a new version of LVGL can change it. */

#include "draw_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>

#include <src/image/lv_image_decoder_private.h>

#include <string.h>

enum { PIXEL_SIZE = 4 }; /* bytes: red, green, blue and alpha */

/* The memory for the pixels of one image. It stays for the next image. */
static uint8_t *memory;
static size_t memory_size;

void emp_draw_release_source_pixels(void)
{
    emp_free(memory);
    memory = NULL;
    memory_size = 0;
}

static bool reserve_memory(size_t size)
{
    if (size <= memory_size) {
        return true;
    }
    emp_draw_release_source_pixels();
    memory = emp_alloc(size);
    memory_size = memory != NULL ? size : 0U;
    if (memory == NULL) {
        emp_log(EMP_LOG_ERROR, "There is no memory for the pixels of an image.");
    }
    return memory != NULL;
}

bool emp_draw_can_change(const lv_draw_image_dsc_t *image)
{
#if LV_USE_CANVAS
    if (image->base.obj != NULL && lv_obj_check_type(image->base.obj, &lv_canvas_class)) {
        return true;
    }
#endif
    return lv_image_src_get_type(image->src) == LV_IMAGE_SRC_VARIABLE &&
           (((const lv_image_dsc_t *)image->src)->header.flags & LV_IMAGE_FLAGS_MODIFIABLE) != 0U;
}

/* --- Color formats. Each function writes one row. --- */

static void write_color(uint8_t *pixel, uint32_t red, uint32_t green, uint32_t blue, uint32_t alpha)
{
    pixel[0] = (uint8_t)((red * alpha + 127U) / 255U);
    pixel[1] = (uint8_t)((green * alpha + 127U) / 255U);
    pixel[2] = (uint8_t)((blue * alpha + 127U) / 255U);
    pixel[3] = (uint8_t)alpha;
}

/* pixel_size is 3 or 4. LVGL writes blue first. */
static void read_rgb(const uint8_t *bytes, uint32_t pixel_size, uint32_t count, uint8_t *pixels)
{
    for (size_t i = 0; i < count; i++) {
        const uint8_t *color = &bytes[i * pixel_size];
        uint8_t *pixel = &pixels[i * PIXEL_SIZE];
        pixel[0] = color[2];
        pixel[1] = color[1];
        pixel[2] = color[0];
        pixel[3] = 255U;
    }
}

static void read_argb(const uint8_t *bytes, bool is_multiplied, uint32_t count, uint8_t *pixels)
{
    if (is_multiplied) {
        read_rgb(bytes, PIXEL_SIZE, count, pixels);
        for (size_t i = 0; i < count; i++) {
            pixels[i * PIXEL_SIZE + 3U] = bytes[i * PIXEL_SIZE + 3U];
        }
        return;
    }
    for (size_t i = 0; i < count; i++) {
        const uint8_t *color = &bytes[i * PIXEL_SIZE];
        write_color(&pixels[i * PIXEL_SIZE], color[2], color[1], color[0], color[3]);
    }
}

/* alphas can be NULL. */
static void read_rgb565(const uint8_t *bytes, const uint8_t *alphas, uint32_t count, uint8_t *pixels)
{
    for (size_t i = 0; i < count; i++) {
        const uint32_t color = bytes[2U * i] | (uint32_t)bytes[2U * i + 1U] << 8U;
        const uint32_t red = (color >> 11U) * 255U / 31U;
        const uint32_t green = (color >> 5U & 63U) * 255U / 63U;
        const uint32_t blue = (color & 31U) * 255U / 31U;
        write_color(&pixels[i * PIXEL_SIZE], red, green, blue, alphas != NULL ? alphas[i] : 255U);
    }
}

/* A pixel has its brightness and then, if pixel_size is 2, its alpha. */
static void read_gray(const uint8_t *bytes, uint32_t pixel_size, uint32_t count, uint8_t *pixels)
{
    for (size_t i = 0; i < count; i++) {
        const uint8_t *gray = &bytes[i * pixel_size];
        write_color(&pixels[i * PIXEL_SIZE], gray[0], gray[0], gray[0], pixel_size == 2U ? gray[1] : 255U);
    }
}

static void read_alpha(const uint8_t *bytes, uint32_t count, uint8_t *pixels)
{
    for (size_t i = 0; i < count; i++) {
        (void)memset(&pixels[i * PIXEL_SIZE], bytes[i], PIXEL_SIZE);
    }
}

/* Returns false if the renderer does not support the color format. */
static bool read_row(const lv_draw_buf_t *image, uint32_t row, uint32_t count, uint8_t *pixels)
{
    const uint32_t stride = image->header.stride;
    const uint8_t *bytes = image->data + (size_t)row * stride;
    switch ((lv_color_format_t)image->header.cf) {
    case LV_COLOR_FORMAT_ARGB8888:
        read_argb(bytes, (image->header.flags & LV_IMAGE_FLAGS_PREMULTIPLIED) != 0U, count, pixels);
        return true;
    case LV_COLOR_FORMAT_ARGB8888_PREMULTIPLIED:
        read_argb(bytes, true, count, pixels);
        return true;
    case LV_COLOR_FORMAT_XRGB8888:
        read_rgb(bytes, 4, count, pixels);
        return true;
    case LV_COLOR_FORMAT_RGB888:
        read_rgb(bytes, 3, count, pixels);
        return true;
    case LV_COLOR_FORMAT_RGB565:
        read_rgb565(bytes, NULL, count, pixels);
        return true;
    case LV_COLOR_FORMAT_RGB565A8: /* The alphas of all rows come after the colors of all rows. */
        read_rgb565(bytes, image->data + (size_t)image->header.h * stride + (size_t)row * (stride / 2U), count, pixels);
        return true;
    case LV_COLOR_FORMAT_L8:
        read_gray(bytes, 1, count, pixels);
        return true;
    case LV_COLOR_FORMAT_AL88:
        read_gray(bytes, 2, count, pixels);
        return true;
    case LV_COLOR_FORMAT_A8:
        read_alpha(bytes, count, pixels);
        return true;
    default:
        emp_draw_unsupported("the color format of an image");
        return false;
    }
}

/* --- Decoder --- */

/* Copies the pixels that the decoder has now. area is their position in the image. */
static bool copy_area(const lv_image_decoder_dsc_t *decoder, const lv_area_t *area)
{
    const uint32_t width = decoder->header.w;
    const uint32_t height = decoder->header.h;
    if (area->x1 < 0 || area->y1 < 0 || area->x1 > area->x2 || area->y1 > area->y2 || (uint32_t)area->x2 >= width ||
        (uint32_t)area->y2 >= height || decoder->decoded == NULL || decoder->decoded->data == NULL) {
        return false;
    }
    const uint32_t count = (uint32_t)lv_area_get_width(area);
    const uint32_t row_count = (uint32_t)lv_area_get_height(area);
    if (count > decoder->decoded->header.w || row_count > decoder->decoded->header.h) {
        return false;
    }
    bool is_supported = true;
    for (uint32_t row = 0; row < row_count && is_supported; row++) {
        const size_t start = ((size_t)area->y1 + row) * width + (size_t)area->x1;
        is_supported = read_row(decoder->decoded, row, count, &memory[start * PIXEL_SIZE]);
    }
    return is_supported;
}

/* Some decoders give the full image, and some give only a few rows for each call. */
static bool copy_image(lv_image_decoder_dsc_t *decoder)
{
    const lv_area_t full = {.x2 = (int32_t)decoder->header.w - 1, .y2 = (int32_t)decoder->header.h - 1};
    if (decoder->decoded != NULL) {
        return copy_area(decoder, &full);
    }
    lv_area_t area = {LV_COORD_MIN, LV_COORD_MIN, LV_COORD_MIN, LV_COORD_MIN};
    bool is_complete = false;
    const size_t calls_max = (size_t)decoder->header.w * decoder->header.h;
    for (size_t i = 0; i < calls_max && !is_complete; i++) {
        if (lv_image_decoder_get_area(decoder, &full, &area) != LV_RESULT_OK || !copy_area(decoder, &area)) {
            return false;
        }
        is_complete = area.x2 == full.x2 && area.y2 == full.y2;
    }
    return is_complete;
}

bool emp_draw_read_source(const void *source, emp_draw_source_pixels_t *pixels)
{
    lv_image_decoder_dsc_t decoder;
    if (lv_image_decoder_open(&decoder, source, NULL) != LV_RESULT_OK) {
        emp_draw_unsupported("an image that the decoders of LVGL cannot read");
        return false;
    }
    const uint32_t width = decoder.header.w; /* 16 bits, thus the size below cannot be too large for 64 bits. */
    const uint32_t height = decoder.header.h;
    const uint64_t size = (uint64_t)width * height * PIXEL_SIZE;
    const bool is_read = size > 0U && size <= SIZE_MAX && reserve_memory((size_t)size) && copy_image(&decoder);
    *pixels = (emp_draw_source_pixels_t){
        .bytes = memory,
        .width = width,
        .height = height,
        .has_color = is_read && decoder.decoded->header.cf != LV_COLOR_FORMAT_A8,
    };
    lv_image_decoder_close(&decoder);
    return is_read;
}
