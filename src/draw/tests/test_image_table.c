/* The renderer keeps a list of its images. The list gets memory at the first image, and it grows with the number of images. */

#include "draw_test.h"

#include <empennage/log.h>
#include <empennage/testkit.h>

#include <emp_internal/memory.h>

enum {
    WIDTH = 96,
    HEIGHT = 64,
    SMALL = 5, /* the size of the images in pixels */
    COLUMNS = 16,
    IMAGE_COUNT = 160,
    LARGE_SIZE = 8192 /* bytes. In these frames, only the list needs a block of this size. */
};

static uint8_t pixels[IMAGE_COUNT][SMALL * SMALL * 4];
static lv_image_dsc_t images[IMAGE_COUNT];
static int32_t visible_count;
static unsigned int error_count;
static unsigned int refused_count;

static void count_error(emp_log_level_t level, const char *message, void *user_data)
{
    (void)message;
    (void)user_data;
    error_count += level == EMP_LOG_ERROR ? 1U : 0U;
}

static bool refuse_large(size_t size)
{
    refused_count += size >= LARGE_SIZE ? 1U : 0U;
    return size >= LARGE_SIZE;
}

/* Each image has its own source and color. */
static void make_images(void)
{
    for (int32_t i = 0; i < IMAGE_COUNT; i++) {
        const lv_color32_t color = {
            .red = (uint8_t)(i % 7 * 36), .green = (uint8_t)(i % 11 * 23), .blue = (uint8_t)i, .alpha = 255};
        for (size_t j = 0; j < (size_t)SMALL * SMALL; j++) {
            (void)lv_memcpy(&pixels[i][j * 4U], &color, 4);
        }
        images[i] = (lv_image_dsc_t){
            .header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_XRGB8888, .w = SMALL, .h = SMALL,
                       .stride = SMALL * 4},
            .data_size = sizeof(pixels[i]),
            .data = pixels[i],
        };
    }
}

static void draw_images(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    for (int32_t i = 0; i < visible_count; i++) {
        lv_draw_image_dsc_t image;
        lv_draw_image_dsc_init(&image);
        image.src = &images[i];
        const int32_t x = 8 + i % COLUMNS * SMALL;
        const int32_t y = 7 + i / COLUMNS * SMALL;
        lv_draw_image(layer, &image, &(lv_area_t){.x1 = x, .y1 = y, .x2 = x + SMALL - 1, .y2 = y + SMALL - 1});
    }
}

static void draw_frame(lv_obj_t *canvas, int32_t count)
{
    visible_count = count;
    (void)lv_obj_invalidate(canvas);
    emp_check(emp_test_run(10) == EMP_OK, "the app draws a frame");
}

/* Draws a frame in which each large allocation fails. Returns the number of these allocations. */
static unsigned int draw_with_low_memory(lv_obj_t *canvas, int32_t count)
{
    refused_count = 0;
    emp_memory_simulate_failure(refuse_large);
    draw_frame(canvas, count);
    emp_memory_simulate_failure(NULL);
    return refused_count;
}

static void check_first_image(lv_obj_t *canvas)
{
    emp_check(draw_with_low_memory(canvas, 0) == 0U, "a frame without an image needs no memory for the list");
    emp_check(error_count == 0U, "a frame without an image has no error");
    emp_check(draw_with_low_memory(canvas, 1) > 0U, "the first image needs memory for the list");
    emp_check(error_count > 0U, "the log has the reason of the missing image");
    error_count = 0;
    draw_frame(canvas, 1);
    emp_check_image("image_table_one");
}

static void check_growth(lv_obj_t *canvas)
{
    emp_check(draw_with_low_memory(canvas, IMAGE_COUNT) > 0U, "more images need a larger list");
    emp_check_image("image_table_all"); /* New images replaced the images with the oldest use. */
    draw_frame(canvas, IMAGE_COUNT);
    emp_check_image("image_table_all");
}

static void check_steady(lv_obj_t *canvas)
{
    const uint64_t allocations = emp_test_own_allocation_count();
    for (int i = 0; i < 5; i++) {
        draw_frame(canvas, IMAGE_COUNT);
    }
    emp_check(emp_test_own_allocation_count() == allocations, "a steady frame allocates no memory in Empennage");
}

int main(void)
{
    make_images();
    emp_log_set(count_error, NULL);
    start_test(WIDTH, HEIGHT);
    lv_obj_t *canvas = start_drawing(draw_images, NULL);
    draw_frame(canvas, 0); /* The first frame can make buffers. */
    check_first_image(canvas);
    check_growth(canvas);
    check_steady(canvas);
    emp_check(error_count == 0U, "all images are visible");
    const int result = stop_test();
    emp_log_set(NULL, NULL);
    return result;
}
