/* A frame can show more images than the GPU module has textures, because small images share a texture. */

#include "draw_test.h"
#include "image_data.h"

#include <empennage/log.h>
#include <empennage/testkit.h>

enum {
    WIDTH = 320,
    HEIGHT = 240,
    SMALL = 5,        /* the size of the small images in pixels */
    COLUMNS = 60,
    IMAGE_COUNT = 2100 /* more than the renderer can keep */
};

static void count_error(emp_log_level_t level, const char *message, void *user_data)
{
    (void)message;
    unsigned int *count = user_data;
    *count += level == EMP_LOG_ERROR ? 1U : 0U;
}

/* Each image has its own source and color. */
static void draw_images(lv_event_t *event)
{
    static uint8_t pixels[IMAGE_COUNT][SMALL * SMALL * 4];
    static lv_image_dsc_t images[IMAGE_COUNT];
    lv_layer_t *layer = lv_event_get_layer(event);
    for (int32_t i = 0; i < IMAGE_COUNT; i++) {
        const lv_color32_t color = {
            .red = (uint8_t)(i % 7 * 36), .green = (uint8_t)(i % 11 * 23), .blue = (uint8_t)(i / 9), .alpha = 255};
        for (size_t j = 0; j < (size_t)SMALL * SMALL; j++) {
            (void)lv_memcpy(&pixels[i][j * 4U], &color, 4);
        }
        images[i] = (lv_image_dsc_t){
            .header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_XRGB8888, .w = SMALL, .h = SMALL,
                       .stride = SMALL * 4},
            .data_size = sizeof(pixels[i]),
            .data = pixels[i],
        };
        lv_draw_image_dsc_t image;
        lv_draw_image_dsc_init(&image);
        image.src = &images[i];
        const int32_t x = 4 + i % COLUMNS * SMALL;
        const int32_t y = 4 + i / COLUMNS * SMALL;
        lv_draw_image(layer, &image, &(lv_area_t){.x1 = x, .y1 = y, .x2 = x + SMALL - 1, .y2 = y + SMALL - 1});
    }
}

int main(void)
{
    static unsigned int error_count;
    emp_log_set(count_error, &error_count);
    start_test(WIDTH, HEIGHT);
    lv_obj_t *canvas = start_drawing(draw_images, NULL);
    emp_check_image("many_images");
    (void)lv_obj_invalidate(canvas);
    emp_check_image("many_images");
    emp_check(error_count == 0U, "all images are visible");
    const int result = stop_test();
    emp_log_set(NULL, NULL);
    return result;
}
