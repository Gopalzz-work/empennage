/* Blur of a backdrop, blur of the content of a widget, and shadows with the shape of an image or of a line. */

#include "draw_test.h"
#include "image_data.h"

#include <empennage/testkit.h>

#include <emp_internal/gpu.h>

enum { BLUE = 0x2563EB, PINK = 0xEC4899, DARK = 0x27272A, YELLOW = 0xFACC15 };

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

/* Stripes in two directions show the direction of a blur. */
static void add_stripes(lv_obj_t *parent, int32_t width, int32_t height)
{
    for (int32_t x = 0; x < width; x += 32) {
        (void)add_box(parent, x, 0, 16, height, YELLOW);
    }
    for (int32_t y = 0; y < height; y += 40) {
        (void)add_box(parent, 0, y, width, 6, BLUE);
    }
}

static lv_obj_t *clear_screen(void)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_clean(screen);
    add_stripes(screen, 320, 240);
    return screen;
}

static lv_obj_t *add_glass(lv_obj_t *parent, int32_t x, int32_t y, int32_t blur, int32_t corner_radius)
{
    lv_obj_t *glass = add_box(parent, x, y, 64, 56, 0xFFFFFF);
    lv_obj_set_style_bg_opa(glass, LV_OPA_20, 0);
    lv_obj_set_style_radius(glass, corner_radius, 0);
    lv_obj_set_style_blur_radius(glass, blur, 0);
    lv_obj_set_style_blur_backdrop(glass, true, 0);
    return glass;
}

/* LVGL blurs the full area of a backdrop, also outside the round corners. */
static void check_backdrop(void)
{
    static const int32_t blurs[] = {1, 5, 12, 60};
    lv_obj_t *screen = clear_screen();
    for (int32_t i = 0; i < (int32_t)(sizeof(blurs) / sizeof(blurs[0])); i++) {
        (void)add_glass(screen, 10 + i * 78, 10, blurs[i], 0);
        (void)add_glass(screen, 10 + i * 78, 76, blurs[i], 24);
    }
    lv_obj_t *precise = add_glass(screen, 10, 146, 12, 10);
    lv_obj_set_style_blur_quality(precise, LV_BLUR_QUALITY_PRECISION, 0);

    /* The backdrop is a transparent layer. */
    lv_obj_t *layer = add_box(screen, 90, 140, 150, 90, DARK);
    lv_obj_set_style_bg_opa(layer, LV_OPA_TRANSP, 0);
    lv_obj_set_style_opa_layered(layer, LV_OPA_80, 0);
    (void)add_box(layer, 20, 20, 60, 50, PINK);
    (void)add_glass(layer, 44, 14, 5, 20);

    /* A window edge cuts this widget. */
    (void)add_glass(screen, 280, 200, 12, 20);
    emp_check_image("blur_backdrop");
}

static void check_content(void)
{
    lv_obj_t *screen = clear_screen();
    for (int32_t i = 0; i < 3; i++) {
        lv_obj_t *box = add_box(screen, 16 + i * 100, 20, 80, 70, DARK);
        lv_obj_set_style_radius(box, 20, 0);
        lv_obj_set_style_border_width(box, 10, 0);
        lv_obj_set_style_border_color(box, lv_color_hex(PINK), 0);
        lv_obj_set_style_blur_radius(box, 2 + i * 10, 0);
    }
    lv_obj_t *turned = add_glass(screen, 40, 130, 16, 12);
    lv_obj_set_style_transform_rotation(turned, 150, 0);
    lv_obj_t *covered = add_glass(screen, 160, 130, 16, 12);
    (void)add_glass(screen, 190, 150, 16, 12);
    (void)add_box(covered, 10, 10, 20, 20, PINK);
    emp_check_image("blur_content");
}

static void draw_shadows(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = lv_color_hex(BLUE);
    line.width = 10;
    line.round_start = 1;
    line.round_end = 1;
    line.p1 = (lv_point_precise_t){30, 100};
    line.p2 = (lv_point_precise_t){130, 40};
    line.base.drop_shadow_opa = LV_OPA_COVER;
    line.base.drop_shadow_color = lv_color_hex(DARK);
    line.base.drop_shadow_blur_radius = 8;
    line.base.drop_shadow_ofs_y = 12;
    lv_draw_line(layer, &line);

    lv_draw_image_dsc_t image;
    lv_draw_image_dsc_init(&image);
    image.src = lv_event_get_user_data(event);
    image.base.drop_shadow_opa = LV_OPA_70;
    image.base.drop_shadow_color = lv_color_hex(PINK);
    image.base.drop_shadow_blur_radius = 4;
    image.base.drop_shadow_ofs_x = 8;
    image.base.drop_shadow_ofs_y = 8;
    lv_draw_image(layer, &image, &(lv_area_t){200, 40, 200 + IMAGE_WIDTH - 1, 40 + IMAGE_HEIGHT - 1});
}

static void check_shadows(void)
{
    static image_data_t image;
    make_image(&image, LV_COLOR_FORMAT_ARGB8888);
    (void)start_drawing(draw_shadows, &image.image);
    emp_check_image("blur_shadows");
}

static void check_steady(void)
{
    uint32_t gpu_allocations = 0;
    uint64_t allocations = 0;
    for (int i = 0; i < 8; i++) {
        if (i == 3) { /* The first frames can make buffers. */
            gpu_allocations = emp_gpu_allocation_count();
            allocations = emp_test_own_allocation_count();
        }
        (void)lv_obj_invalidate(emp_test_screen());
        emp_check(emp_test_run(10) == EMP_OK, "the app draws the blur again");
    }
    emp_check(emp_gpu_allocation_count() == gpu_allocations, "a steady frame allocates no Vulkan memory");
    emp_check(emp_test_own_allocation_count() == allocations, "a steady frame allocates no memory in Empennage");
}

int main(void)
{
    start_test(320, 240);
    check_backdrop();
    check_steady();
    check_content();
    check_shadows();
    check_steady();
    return stop_test();
}
