/* Layers: opacity of a widget with its children, round corners that cut the children, rotation and scale, and text in
 * these widgets. */

#include "draw_test.h"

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

/* Stripes show the transparent parts of the widgets above them. */
static lv_obj_t *clear_screen(void)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_clean(screen);
    for (int32_t x = 0; x < 320; x += 32) {
        (void)add_box(screen, x, 0, 16, 240, YELLOW);
    }
    return screen;
}

/* A group of boxes that cover each other. The opacity must not make the covered parts visible. */
static lv_obj_t *add_group(lv_obj_t *parent, int32_t x, int32_t y)
{
    lv_obj_t *group = add_box(parent, x, y, 80, 60, BLUE);
    (void)add_box(group, 10, 10, 40, 30, DARK);
    (void)add_box(group, 30, 20, 40, 30, PINK);
    return group;
}

static void check_opacity(void)
{
    lv_obj_t *screen = clear_screen();
    lv_obj_set_style_opa_layered(add_group(screen, 10, 10), LV_OPA_50, 0);

    lv_obj_t *shadow = add_group(screen, 120, 10);
    lv_obj_set_style_opa_layered(shadow, LV_OPA_70, 0);
    lv_obj_set_style_radius(shadow, 12, 0);
    lv_obj_set_style_shadow_width(shadow, 16, 0);
    lv_obj_set_style_shadow_opa(shadow, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_offset_y(shadow, 6, 0);

    lv_obj_t *transparent = add_group(screen, 224, 10);
    lv_obj_set_style_bg_opa(transparent, LV_OPA_TRANSP, 0);
    lv_obj_set_style_opa_layered(transparent, LV_OPA_60, 0);

    /* A layer in a layer in a layer */
    lv_obj_t *outer = add_box(screen, 10, 100, 300, 120, DARK);
    lv_obj_set_style_opa_layered(outer, LV_OPA_80, 0);
    lv_obj_t *middle = add_box(outer, 20, 10, 200, 100, YELLOW);
    lv_obj_set_style_opa_layered(middle, LV_OPA_50, 0);
    lv_obj_set_style_opa_layered(add_group(middle, 10, 20), LV_OPA_50, 0);
    (void)add_box(middle, 110, 20, 60, 60, PINK);
    emp_check_image("layers_opacity");
}

/* The bar goes over all edges of the box. */
static lv_obj_t *add_clipped_box(lv_obj_t *parent, int32_t x, int32_t y, int32_t radius, lv_opa_t opa)
{
    lv_obj_t *box = add_box(parent, x, y, 88, 80, BLUE);
    lv_obj_set_style_radius(box, radius, 0);
    lv_obj_set_style_clip_corner(box, true, 0);
    lv_obj_set_style_bg_opa(box, opa, 0);
    lv_obj_set_style_bg_opa(add_box(box, -10, -10, 60, 40, PINK), LV_OPA_80, 0);
    (void)add_box(box, 40, 50, 60, 40, DARK);
    return box;
}

static void check_clip(void)
{
    lv_obj_t *screen = clear_screen();
    (void)add_clipped_box(screen, 10, 10, 20, LV_OPA_COVER);
    (void)add_clipped_box(screen, 114, 10, 20, LV_OPA_50);
    (void)add_clipped_box(screen, 218, 10, LV_RADIUS_CIRCLE, LV_OPA_TRANSP);

    /* The clipped boxes are in a layer. */
    lv_obj_t *group = add_box(screen, 10, 104, 200, 100, DARK);
    lv_obj_set_style_bg_opa(group, LV_OPA_30, 0);
    lv_obj_set_style_opa_layered(group, LV_OPA_70, 0);
    (void)add_clipped_box(group, 8, 10, 20, LV_OPA_50);
    lv_obj_t *round = add_clipped_box(group, 104, 10, 30, LV_OPA_COVER);
    (void)add_clipped_box(round, 20, 20, 16, LV_OPA_50);

    /* LVGL cuts the indicator with two masks. */
    lv_obj_t *bar = lv_bar_create(screen);
    lv_obj_remove_style_all(bar);
    lv_obj_set_pos(bar, 220, 120);
    lv_obj_set_size(bar, 90, 24);
    lv_obj_set_style_radius(bar, 12, 0);
    lv_obj_set_style_bg_color(bar, lv_color_hex(DARK), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(bar, lv_color_hex(BLUE), LV_PART_INDICATOR);
    lv_obj_set_style_bg_grad_color(bar, lv_color_hex(PINK), LV_PART_INDICATOR);
    lv_obj_set_style_bg_grad_dir(bar, LV_GRAD_DIR_HOR, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(bar, 4, LV_PART_INDICATOR);
    lv_bar_set_value(bar, 60, false);
    emp_check_image("layers_clip");
}

static void check_transforms(void)
{
    lv_obj_t *screen = clear_screen();
    lv_obj_set_style_transform_rotation(add_group(screen, 40, 10), 300, 0);

    lv_obj_t *scaled = add_group(screen, 130, 10);
    lv_obj_set_style_transform_scale(scaled, 300, 0);
    lv_obj_t *small = add_group(screen, 240, 10);
    lv_obj_set_style_transform_scale(small, 160, 0);

    lv_obj_t *both = add_group(screen, 40, 130);
    lv_obj_set_style_transform_pivot_x(both, lv_pct(50), 0);
    lv_obj_set_style_transform_pivot_y(both, lv_pct(50), 0);
    lv_obj_set_style_transform_rotation(both, 3300, 0);
    lv_obj_set_style_transform_scale(both, 320, 0);
    lv_obj_set_style_opa_layered(both, LV_OPA_70, 0);
    lv_obj_set_style_radius(both, 10, 0);

    /* A turned widget in a widget with round corners in a turned widget */
    lv_obj_t *outer = add_clipped_box(screen, 190, 130, 24, LV_OPA_COVER);
    lv_obj_set_style_transform_rotation(outer, 100, 0);
    lv_obj_set_style_transform_rotation(add_group(outer, 30, 10), 200, 0);
    emp_check_image("layers_turned");
}

/* --- Text --- */

static lv_obj_t *add_label(lv_obj_t *parent, int32_t x, int32_t y, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_remove_style_all(label);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_set_pos(label, x, y);
    lv_label_set_text(label, text);
    return label;
}

/* The renderer makes the image of a glyph at its first use. This stops the pass of the layer and resumes it. The parts
 * of the layer before and after the text must stay visible. */
static void check_text(void)
{
    lv_obj_t *screen = clear_screen();
    lv_obj_t *transparent = add_group(screen, 200, 30);
    lv_obj_set_style_opa_layered(transparent, LV_OPA_70, 0);
    (void)add_label(transparent, 4, 24, "Opacity");
    (void)add_box(transparent, 60, 4, 16, 16, YELLOW);

    lv_obj_t *turned = add_group(screen, 60, 130);
    lv_obj_set_style_transform_rotation(turned, 200, 0);
    (void)add_label(turned, 4, 24, "Rotation");

    /* The clip area cuts the text on each side. The clipped box is in a layer. */
    lv_obj_t *group = add_box(screen, 180, 120, 130, 100, DARK);
    lv_obj_set_style_opa_layered(group, LV_OPA_80, 0);
    lv_obj_t *clipped = add_clipped_box(group, 20, 10, 30, LV_OPA_50);
    lv_obj_t *lines = add_label(clipped, -6, -4, "Round clip\nRound clip\nRound clip\nRound clip\nRound clip");
    lv_obj_set_style_text_line_space(lines, 4, 0);
    emp_check_image("layers_text");

    lv_obj_t *label = add_label(transparent, 6, 42, "");
    emp_check(emp_test_run(0) == EMP_OK, "the app draws an empty label");
    lv_label_set_text(label, "New: 12345");
    emp_check_image("layers_new_glyphs");
}

/* LVGL draws only a part of a layer again. The image must stay equal. */
static void check_parts(void)
{
    static const lv_area_t parts[] = {{30, 20, 90, 60}, {17, 111, 121, 190}, {200, 130, 260, 170}, {3, 3, 4, 230}};
    for (size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
        (void)lv_obj_invalidate_area(emp_test_screen(), &parts[i]);
        emp_check(emp_test_run(0) == EMP_OK, "the app draws a part of the window again");
    }
    emp_check_image("layers_clip");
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
        emp_check(emp_test_run(10) == EMP_OK, "the app draws the layers again");
    }
    emp_check(emp_gpu_allocation_count() == gpu_allocations, "a steady frame allocates no Vulkan memory");
    emp_check(emp_test_own_allocation_count() == allocations, "a steady frame allocates no memory in Empennage");
}

int main(void)
{
    start_test(320, 240);
    check_opacity();
    check_steady();
    check_clip();
    check_steady();
    check_parts();
    check_transforms();
    check_steady();
    check_text();
    check_steady();
    return stop_test();
}
