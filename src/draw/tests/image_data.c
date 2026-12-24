#include "image_data.h"

#include <empennage/testkit.h>

/* The pixels before the change to a color format */
static lv_color32_t pattern(uint32_t x, uint32_t y)
{
    if (x == 4U || y == 6U) {
        return (lv_color32_t){.red = 24, .green = 24, .blue = 27, .alpha = 255};
    }
    return (lv_color32_t){
        .red = (uint8_t)(x * 8U),
        .green = (uint8_t)(255U - y * 10U),
        .blue = (uint8_t)(255U - x * 4U),
        .alpha = y >= 16U ? (uint8_t)(x * 8U) : 255,
    };
}

static uint8_t multiplied(uint8_t value, uint8_t alpha)
{
    return (uint8_t)((value * alpha + 127) / 255);
}

static uint8_t gray(lv_color32_t color)
{
    return (uint8_t)((color.red * 77 + color.green * 151 + color.blue * 28) / 256);
}

static void write_rgb565(uint8_t *bytes, lv_color32_t color)
{
    const unsigned int value =
        (color.red >> 3U) * 2048U + (color.green >> 2U) * 32U + (color.blue >> 3U);
    bytes[0] = (uint8_t)(value & 255U);
    bytes[1] = (uint8_t)(value >> 8U);
}

static void write_pixel(uint8_t *bytes, lv_color_format_t format, lv_color32_t color)
{
    switch (format) {
    case LV_COLOR_FORMAT_ARGB8888_PREMULTIPLIED:
        color.red = multiplied(color.red, color.alpha);
        color.green = multiplied(color.green, color.alpha);
        color.blue = multiplied(color.blue, color.alpha);
        (void)lv_memcpy(bytes, &color, 4);
        break;
    case LV_COLOR_FORMAT_ARGB8888:
        (void)lv_memcpy(bytes, &color, 4);
        break;
    case LV_COLOR_FORMAT_XRGB8888:
    case LV_COLOR_FORMAT_RGB888:
        (void)lv_memcpy(bytes, &color, 3);
        break;
    case LV_COLOR_FORMAT_RGB565:
    case LV_COLOR_FORMAT_RGB565A8:
        write_rgb565(bytes, color);
        break;
    case LV_COLOR_FORMAT_A8:
        bytes[0] = color.alpha;
        break;
    case LV_COLOR_FORMAT_AL88:
        bytes[1] = color.alpha;
        bytes[0] = gray(color);
        break;
    default:
        emp_check(format == LV_COLOR_FORMAT_L8, "the test knows the color format");
        bytes[0] = gray(color);
        break;
    }
}

static void write_header(image_data_t *data, uint32_t width, uint32_t height, lv_color_format_t format)
{
    const uint32_t stride = width * lv_color_format_get_size(format);
    data->image = (lv_image_dsc_t){
        .header = {.magic = LV_IMAGE_HEADER_MAGIC,
                   .cf = (uint32_t)format & 255U,
                   .w = width & 0xFFFFU,
                   .h = height & 0xFFFFU,
                   .stride = stride & 0xFFFFU},
        .data_size = stride * height,
        .data = data->bytes,
    };
}

void make_image(image_data_t *data, lv_color_format_t format)
{
    write_header(data, IMAGE_WIDTH, IMAGE_HEIGHT, format);
    const uint32_t pixel_size = lv_color_format_get_size(format);
    uint8_t *alpha = data->bytes + data->image.data_size;
    for (uint32_t y = 0; y < IMAGE_HEIGHT; y++) {
        for (uint32_t x = 0; x < IMAGE_WIDTH; x++) {
            write_pixel(&data->bytes[(y * IMAGE_WIDTH + x) * pixel_size], format, pattern(x, y));
            if (format == LV_COLOR_FORMAT_RGB565A8) {
                alpha[y * IMAGE_WIDTH + x] = pattern(x, y).alpha;
            }
        }
    }
    if (format == LV_COLOR_FORMAT_RGB565A8) {
        data->image.data_size += IMAGE_WIDTH * IMAGE_HEIGHT;
    }
}

void make_plain_image(image_data_t *data, uint32_t width, uint32_t height, uint32_t color)
{
    write_header(data, width, height, LV_COLOR_FORMAT_XRGB8888);
    const lv_color_t rgb = lv_color_hex(color);
    for (uint32_t i = 0; i < width * height; i++) {
        write_pixel(&data->bytes[4U * i], LV_COLOR_FORMAT_XRGB8888,
                    (lv_color32_t){.red = rgb.red, .green = rgb.green, .blue = rgb.blue, .alpha = 255});
    }
}
