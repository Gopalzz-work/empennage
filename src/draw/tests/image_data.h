/* Images for the tests, in the color formats of LVGL. */

#ifndef EMP_IMAGE_DATA_H
#define EMP_IMAGE_DATA_H

#include <lvgl.h>

enum { IMAGE_WIDTH = 32, IMAGE_HEIGHT = 24, IMAGE_BYTES_MAX = IMAGE_WIDTH * IMAGE_HEIGHT * 4 + 1024 };

/* An image that does not change after its creation */
typedef struct image_data {
    lv_image_dsc_t image;
    uint8_t bytes[IMAGE_BYTES_MAX];
} image_data_t;

/* Writes an image with a color gradient, two dark lines and a transparent part. A format without a color or without an
 * alpha loses that part. */
void make_image(image_data_t *data, lv_color_format_t format);

/* Writes an image with one color in LV_COLOR_FORMAT_XRGB8888. The size is IMAGE_WIDTH x IMAGE_HEIGHT or less. */
void make_plain_image(image_data_t *data, uint32_t width, uint32_t height, uint32_t color);

#endif
