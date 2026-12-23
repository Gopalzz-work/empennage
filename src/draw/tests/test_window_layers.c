/* Three windows of different sizes share the textures of the images, the layers and the blur. The images of one window alone
 * and of three windows are equal, and a steady frame allocates nothing. */

#include "draw_test.h"
#include "image_data.h"

#include <empennage/testkit.h>
#include <empennage/window.h>

#include <emp_internal/gpu.h>

enum { BLUE = 0x2563EB, PINK = 0xEC4899, DARK = 0x27272A, YELLOW = 0xFACC15, WINDOWS = 3, LONG = 280, SHORT = 90 };

/* The texture for the layer of one window is too small for the layers of the other windows. */
typedef struct view {
    emp_window_t *window;
    int32_t width;
    int32_t height;
    const char *image;
} view_t;

static view_t views[WINDOWS] = {
    {.width = LONG, .height = SHORT, .image = "window_layers_wide"},
    {.width = SHORT, .height = LONG, .image = "window_layers_high"},
    {.width = 170, .height = 170, .image = "window_layers_square"},
};

static image_data_t image;

/* --- Widgets --- */

static lv_obj_t *add_box(lv_obj_t *parent, int32_t x, int32_t y, int32_t width, int32_t height, uint32_t color)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_scrollable(box, false);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, width, height);
    lv_obj_set_style_bg_color(box, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    return box;
}

static void add_image(lv_obj_t *parent, int32_t x, int32_t y)
{
    lv_obj_t *widget = lv_image_create(parent);
    lv_image_set_src(widget, &image.image);
    lv_obj_set_pos(widget, x, y);
}

/* The large layer has almost the size of the window. */
static void add_widgets(const view_t *view)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_clean(screen);
    lv_obj_remove_style_all(screen);
    lv_obj_set_scrollable(screen, false);
    lv_obj_set_style_bg_color(screen, lv_color_hex(YELLOW), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_t *layer = add_box(screen, 4, 4, view->width - 8, view->height - 8, DARK);
    lv_obj_set_style_opa_layered(layer, LV_OPA_80, 0);
    lv_obj_set_style_radius(layer, 12, 0);
    lv_obj_set_style_clip_corner(layer, true, 0);
    (void)add_box(layer, -4, -4, view->width / 2, view->height / 2, BLUE);
    add_image(layer, 10, 10);
    (void)add_box(layer, 44, 36, 24, 30, PINK);
    lv_obj_t *glass = add_box(screen, 30, 30, 44, 40, 0xFFFFFF);
    lv_obj_set_style_bg_opa(glass, LV_OPA_20, 0);
    lv_obj_set_style_blur_radius(glass, 5, 0);
    lv_obj_set_style_blur_backdrop(glass, true, 0);
    add_image(screen, 40, 40);
}

/* --- Checks --- */

static void draw_all_again(void)
{
    for (int i = 0; i < WINDOWS; i++) {
        (void)lv_obj_invalidate(emp_window_screen(views[i].window));
    }
    emp_check(emp_test_run(10) == EMP_OK, "all windows draw a frame");
}

static void check_images(void)
{
    draw_all_again();
    for (int i = 0; i < WINDOWS; i++) {
        emp_check(emp_test_select_window(views[i].window) == EMP_OK, "the test selects a window");
        emp_check_image(views[i].image);
    }
}

static void check_one_window(void)
{
    for (int i = 0; i < WINDOWS; i++) {
        emp_check(emp_test_resize(views[i].width, views[i].height) == EMP_OK, "the window changes its size");
        add_widgets(&views[i]);
        emp_check_image(views[i].image);
    }
}

static void open_windows(void)
{
    for (int i = 0; i < WINDOWS; i++) {
        const emp_window_desc_t desc = {.width = views[i].width, .height = views[i].height};
        emp_check(emp_window_open(&desc, &views[i].window) == EMP_OK && emp_test_select_window(views[i].window) == EMP_OK,
                  "a window opens");
        add_widgets(&views[i]);
    }
}

static void check_steady(void)
{
    uint32_t gpu_allocations = 0;
    uint64_t allocations = 0;
    for (int i = 0; i < 12; i++) {
        if (i == 4) { /* The first frames can make buffers and textures. */
            gpu_allocations = emp_gpu_allocation_count();
            allocations = emp_test_own_allocation_count();
        }
        draw_all_again();
    }
    emp_check(emp_gpu_allocation_count() == gpu_allocations, "a steady frame allocates no Vulkan memory");
    emp_check(emp_test_own_allocation_count() == allocations, "a steady frame allocates no memory in Empennage");
}

/* The app changes the pixels of an image that all windows show. */
static void check_new_image(void)
{
    make_plain_image(&image, IMAGE_WIDTH, IMAGE_HEIGHT, PINK);
    lv_image_cache_drop(&image.image);
    draw_all_again();
    make_image(&image, LV_COLOR_FORMAT_ARGB8888);
    lv_image_cache_drop(&image.image);
    check_images();
}

int main(void)
{
    make_image(&image, LV_COLOR_FORMAT_ARGB8888);
    start_test(LONG, SHORT);
    check_one_window();
    open_windows();
    check_images();
    check_steady();
    check_images();
    check_new_image();
    emp_check(emp_window_close(views[1].window) == EMP_OK, "one window closes");
    for (int i = 0; i < WINDOWS; i += 2) {
        (void)lv_obj_invalidate(emp_window_screen(views[i].window));
        emp_check(emp_test_select_window(views[i].window) == EMP_OK, "the test selects a window");
        emp_check_image(views[i].image);
    }
    return stop_test();
}
