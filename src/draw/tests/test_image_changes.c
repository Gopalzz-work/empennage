/* An image source can change or go away. draw_private.h defines when the renderer reads it again. */

#include "draw_test.h"
#include "image_data.h"

#include <empennage/testkit.h>

#include <emp_internal/gpu.h>

#include <string.h>

enum { WIDTH = 96, HEIGHT = 64, RED = 0xDC2626, BLUE = 0x2563EB };

static lv_obj_t *add_image(const void *source)
{
    lv_obj_clean(emp_test_screen());
    lv_obj_t *image = lv_image_create(emp_test_screen());
    lv_image_set_src(image, source);
    lv_obj_center(image);
    return image;
}

/* --- Variables --- */

/* Returns the widget with a blue image. */
static lv_obj_t *check_variable(image_data_t *data)
{
    make_plain_image(data, IMAGE_WIDTH, IMAGE_HEIGHT, RED);
    lv_obj_t *widget = add_image(&data->image);
    emp_check_image("image_red");

    make_plain_image(data, IMAGE_WIDTH, IMAGE_HEIGHT, BLUE);
    lv_image_cache_drop(&data->image);
    (void)lv_obj_invalidate(widget);
    emp_check_image("image_blue");

    make_plain_image(data, IMAGE_WIDTH, IMAGE_HEIGHT, RED);
    lv_image_cache_drop(NULL);
    (void)lv_obj_invalidate(widget);
    emp_check_image("image_red");
    return widget;
}

/* The memory of a removed image can contain a different image later. */
static void check_other_image(image_data_t *data)
{
    make_plain_image(data, 20, 10, BLUE);
    (void)add_image(&data->image);
    emp_check_image("image_small");
    make_plain_image(data, IMAGE_WIDTH, IMAGE_HEIGHT, BLUE);
    (void)add_image(&data->image);
    emp_check_image("image_blue");
}

/* --- Files --- */

static image_data_t file_content;
static uint32_t file_position;

static void *open_file(lv_fs_drv_t *driver, const char *path, lv_fs_mode_t mode)
{
    (void)driver;
    file_position = 0;
    return mode == LV_FS_MODE_RD && strcmp(path, "image.bin") == 0 ? &file_content : NULL;
}

static lv_fs_res_t close_file(lv_fs_drv_t *driver, void *file)
{
    (void)driver;
    (void)file;
    return LV_FS_RES_OK;
}

/* The file has the header of the image and then its pixels. */
static lv_fs_res_t read_file(lv_fs_drv_t *driver, void *file, void *bytes, uint32_t count, uint32_t *read_count)
{
    (void)driver;
    static uint8_t content[sizeof(lv_image_header_t) + IMAGE_BYTES_MAX];
    const image_data_t *data = file;
    (void)lv_memcpy(content, &data->image.header, sizeof(data->image.header));
    (void)lv_memcpy(content + sizeof(data->image.header), data->bytes, data->image.data_size);
    const uint32_t size = (uint32_t)sizeof(data->image.header) + data->image.data_size;
    *read_count = LV_MIN(count, size - LV_MIN(file_position, size));
    (void)lv_memcpy(bytes, content + file_position, *read_count);
    file_position += *read_count;
    return LV_FS_RES_OK;
}

static lv_fs_res_t move_in_file(lv_fs_drv_t *driver, void *file, uint32_t position, lv_fs_whence_t whence)
{
    (void)driver;
    (void)file;
    file_position = position;
    return whence == LV_FS_SEEK_SET ? LV_FS_RES_OK : LV_FS_RES_NOT_IMP;
}

static lv_fs_res_t get_position(lv_fs_drv_t *driver, void *file, uint32_t *position)
{
    (void)driver;
    (void)file;
    *position = file_position;
    return LV_FS_RES_OK;
}

static void check_file(void)
{
    static lv_fs_drv_t driver;
    lv_fs_drv_init(&driver);
    driver.letter = 'T';
    driver.open_cb = open_file;
    driver.close_cb = close_file;
    driver.read_cb = read_file;
    driver.seek_cb = move_in_file;
    driver.tell_cb = get_position;
    lv_fs_drv_register(&driver);

    make_plain_image(&file_content, IMAGE_WIDTH, IMAGE_HEIGHT, RED);
    lv_obj_t *widget = add_image("T:image.bin");
    emp_check_image("image_red");
    make_plain_image(&file_content, IMAGE_WIDTH, IMAGE_HEIGHT, BLUE);
    lv_image_cache_drop("T:image.bin");
    (void)lv_obj_invalidate(widget);
    emp_check_image("image_blue");
}

/* --- Pixels that the app can change at any time --- */

static void check_canvas(void)
{
    static uint8_t pixels[IMAGE_WIDTH * IMAGE_HEIGHT * 4];
    lv_obj_clean(emp_test_screen());
    lv_obj_t *canvas = lv_canvas_create(emp_test_screen());
    lv_canvas_set_buffer(canvas, pixels, IMAGE_WIDTH, IMAGE_HEIGHT, LV_COLOR_FORMAT_XRGB8888);
    lv_obj_center(canvas);
    lv_canvas_fill_bg(canvas, lv_color_hex(RED), LV_OPA_COVER);
    emp_check_image("image_red");
    lv_canvas_fill_bg(canvas, lv_color_hex(BLUE), LV_OPA_COVER);
    emp_check_image("image_blue");
}

/* The app draws into the canvas with the functions of LVGL, and it can then read the pixels. The software renderer draws them.
 * draw_canvas_without_software has the checks of a build without it. */
#if LV_USE_DRAW_SW
static void check_canvas_drawing(void)
{
    static uint8_t pixels[IMAGE_WIDTH * IMAGE_HEIGHT * 4];
    const lv_area_t full = {0, 0, IMAGE_WIDTH - 1, IMAGE_HEIGHT - 1};
    const lv_area_t box = {4, 4, 23, 17};
    lv_obj_clean(emp_test_screen());
    lv_obj_t *canvas = lv_canvas_create(emp_test_screen());
    lv_canvas_set_buffer(canvas, pixels, IMAGE_WIDTH, IMAGE_HEIGHT, LV_COLOR_FORMAT_XRGB8888);
    lv_obj_center(canvas);

    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.bg_color = lv_color_hex(RED);
    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);
    lv_draw_rect(&layer, &rect, &full);
    lv_layer_t *child = lv_draw_layer_create(&layer, LV_COLOR_FORMAT_ARGB8888, &box);
    emp_check(child != NULL, "LVGL makes a layer");
    rect.bg_color = lv_color_hex(BLUE);
    rect.radius = 6;
    lv_draw_rect(child, &rect, &box);
    lv_draw_image_dsc_t image;
    lv_draw_image_dsc_init(&image);
    image.src = child;
    image.opa = LV_OPA_50;
    lv_draw_layer(&layer, &image, &box);
    lv_canvas_finish_layer(canvas, &layer);

    const lv_color32_t color = lv_canvas_get_px(canvas, 1, 1);
    emp_check(lv_color_eq(lv_color_make(color.red, color.green, color.blue), lv_color_hex(RED)),
              "the memory of the canvas has the pixels");
    emp_check_image("image_canvas");
}
#else
static void check_canvas_drawing(void)
{
}
#endif

static void check_draw_buffer(void)
{
    lv_draw_buf_t *buffer = lv_draw_buf_create(IMAGE_WIDTH, IMAGE_HEIGHT, LV_COLOR_FORMAT_ARGB8888, LV_STRIDE_AUTO);
    emp_check(buffer != NULL, "the draw buffer exists");
    if (buffer == NULL) {
        return;
    }
    static const uint32_t colors[] = {RED, BLUE};
    static const char *const names[] = {"image_red", "image_blue"};
    lv_obj_t *widget = NULL;
    for (size_t i = 0; i < 2; i++) {
        for (uint32_t y = 0; y < IMAGE_HEIGHT; y++) {
            for (uint32_t x = 0; x < IMAGE_WIDTH; x++) {
                const lv_color32_t color = lv_color_to_32(lv_color_hex(colors[i]), LV_OPA_COVER);
                (void)lv_memcpy(lv_draw_buf_goto_xy(buffer, x, y), &color, sizeof(color));
            }
        }
        if (widget == NULL) {
            widget = add_image(buffer);
        }
        (void)lv_obj_invalidate(widget);
        emp_check_image(names[i]);
    }
    lv_obj_delete(widget);
    lv_draw_buf_destroy(buffer);
}

/* --- Steady frames --- */

/* If is_new is true, each frame has new pixels, as an animation. */
static void check_steady(lv_obj_t *widget, const lv_image_dsc_t *image, bool is_new)
{
    uint32_t gpu_allocations = 0;
    uint64_t allocations = 0;
    for (int i = 0; i < 8; i++) {
        if (i == 3) { /* The first frames can make buffers. */
            gpu_allocations = emp_gpu_allocation_count();
            allocations = emp_test_own_allocation_count();
        }
        if (is_new) {
            lv_image_cache_drop(image);
        }
        (void)lv_obj_invalidate(widget);
        emp_check(emp_test_run(10) == EMP_OK, "the app draws the image again");
    }
    emp_check(emp_gpu_allocation_count() == gpu_allocations, "a steady frame allocates no Vulkan memory");
    emp_check(emp_test_own_allocation_count() == allocations, "a steady frame allocates no memory in Empennage");
}

/* A large image has its own texture. */
static void check_steady_large(void)
{
    enum { LARGE = 200 };
    static uint8_t pixels[LARGE * LARGE * 4];
    static const lv_image_dsc_t image = {
        .header = {.magic = LV_IMAGE_HEADER_MAGIC, .cf = LV_COLOR_FORMAT_XRGB8888, .w = LARGE, .h = LARGE,
                   .stride = LARGE * 4},
        .data_size = sizeof(pixels),
        .data = pixels,
    };
    lv_obj_t *widget = add_image(&image);
    check_steady(widget, &image, false);
    check_steady(widget, &image, true);
    lv_obj_delete(widget);
    lv_image_cache_drop(&image);
}

int main(void)
{
    static image_data_t data;
    start_test(WIDTH, HEIGHT);
    lv_obj_t *widget = check_variable(&data);
    check_steady(widget, &data.image, false);
    check_steady(widget, &data.image, true);
    check_steady_large();
    check_other_image(&data);
    check_file();
    check_canvas();
    check_canvas_drawing();
    check_draw_buffer();
    return stop_test();
}
