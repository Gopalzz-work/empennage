/* One golden image for each group of fields. test_layer_images.c and test_text_image.c have the other groups. */

#include "image_test.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

/* Puts one box for each style in rows. */
static void add_boxes(const emp_style_t *styles, size_t count, int32_t columns, int32_t width, int32_t height,
                      int32_t space)
{
    for (size_t i = 0; i < count; i++) {
        const int32_t column = (int32_t)i % columns;
        const int32_t row = (int32_t)i / columns;
        (void)add_box(emp_test_screen(), &styles[i], space + column * (width + space), space + row * (height + space),
                      width, height);
    }
}

static void check_background(void)
{
    static const emp_style_t styles[] = {
        {.bg = EMP_PRIMARY},
        {.bg = EMP_BLUE_500, .bg.opacity = 50},
        {.bg = EMP_RGB(0x0F766E)},
        {.bg = EMP_TRANSPARENT, .border = 1, .border_color = EMP_ZINC_400},
        {.gradient = EMP_GRADIENT_TO_RIGHT, .from = EMP_BLUE_500, .to = EMP_PINK_500},
        {.gradient = EMP_GRADIENT_TO_LEFT, .from = EMP_BLUE_500, .to = EMP_PINK_500},
        {.gradient = EMP_GRADIENT_TO_BOTTOM, .from = EMP_BLUE_500, .to = EMP_PINK_500},
        {.gradient = EMP_GRADIENT_TO_TOP, .from = EMP_BLUE_500, .to = EMP_PINK_500},
        {.gradient = EMP_GRADIENT_TO_RIGHT, .bg = EMP_RED_500, .from = EMP_AMBER_400},
        {.gradient = EMP_GRADIENT_TO_RIGHT, .from = EMP_TRANSPARENT, .to = EMP_AMBER_400, .to.opacity = 50},
        {.gradient = EMP_GRADIENT_NONE, .bg = EMP_GREEN_600, .from = EMP_RED_500},
    };
    (void)clear_screen();
    add_boxes(styles, sizeof(styles) / sizeof(styles[0]), 4, 64, 60, 12);
    emp_check_image("style_background");
}

static void check_space(void)
{
    static const emp_style_t parents[] = {
        {.bg = EMP_WHITE, .pad = 2},
        {.bg = EMP_WHITE, .pad_x = 6, .pad_y = 1},
        {.bg = EMP_WHITE, .pad = 1, .pad_t = 5, .pad_l = 3},
        {.bg = EMP_WHITE, .pad = 2, .border = 4, .border_color = EMP_ZINC_400},
    };
    static const emp_style_t children[] = {{.bg = EMP_BLUE_300}, {.bg = EMP_BLUE_500, .margin_l = 3, .margin_t = 2}};
    lv_obj_t *screen = clear_screen();
    for (size_t i = 0; i < sizeof(parents) / sizeof(parents[0]); i++) {
        const int32_t y = 12 + (int32_t)i * 56;
        lv_obj_t *parent = add_box(screen, &parents[i], 12, y, 200, 48);
        lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_ROW);
        (void)add_box(parent, &children[0], 0, 0, 40, 20);
        (void)add_box(parent, &children[1], 0, 0, 40, 20);
    }
    emp_check_image("style_space");
}

static void check_lines(void)
{
    static const emp_style_t styles[] = {
        {.bg = EMP_WHITE, .border = 1, .border_color = EMP_BORDER},
        {.bg = EMP_WHITE, .border = 4, .border_color = EMP_RED_500, .border_color.opacity = 50},
        {.bg = EMP_WHITE, .border = 2, .border_color = EMP_ZINC_800, .radius = EMP_RADIUS_LG},
        {.bg = EMP_WHITE, .border = 4, .border_color = EMP_ZINC_800, .border_sides = EMP_SIDE_LEFT},
        {.bg = EMP_WHITE, .border = 2, .border_color = EMP_ZINC_800, .border_sides = EMP_SIDE_TOP | EMP_SIDE_BOTTOM},
        {.bg = EMP_WHITE, .border = 2, .border_color = EMP_ZINC_800, .border_sides = EMP_SIDES_NONE},
        {.bg = EMP_WHITE, .outline = 2, .outline_color = EMP_RING},
        {.bg = EMP_WHITE, .outline = 2, .outline_color = EMP_RING, .outline_offset = 2, .radius = EMP_RADIUS_MD},
        {.bg = EMP_WHITE, .outline = 4, .outline_color = EMP_RING, .outline_color.opacity = 50, .border = 1,
         .border_color = EMP_RING, .radius = EMP_RADIUS_FULL},
    };
    (void)clear_screen();
    add_boxes(styles, sizeof(styles) / sizeof(styles[0]), 3, 80, 52, 18);
    emp_check_image("style_lines");
}

static void check_shape(void)
{
    static const emp_style_t styles[] = {
        {.bg = EMP_BLUE_500, .radius = EMP_RADIUS_NONE}, {.bg = EMP_BLUE_500, .radius = EMP_RADIUS_XS},
        {.bg = EMP_BLUE_500, .radius = EMP_RADIUS_SM},   {.bg = EMP_BLUE_500, .radius = EMP_RADIUS_MD},
        {.bg = EMP_BLUE_500, .radius = EMP_RADIUS_LG},   {.bg = EMP_BLUE_500, .radius = EMP_RADIUS_XL},
        {.bg = EMP_BLUE_500, .radius = EMP_RADIUS_2XL},  {.bg = EMP_BLUE_500, .radius = EMP_RADIUS_3XL},
        {.bg = EMP_BLUE_500, .radius = EMP_RADIUS_4XL},  {.bg = EMP_BLUE_500, .radius = EMP_RADIUS_FULL},
    };
    (void)clear_screen();
    add_boxes(styles, sizeof(styles) / sizeof(styles[0]), 4, 65, 48, 12);
    emp_check_image("style_shape");
}

static void check_shadow(void)
{
    static const emp_style_t styles[] = {
        {.bg = EMP_WHITE, .shadow = EMP_SHADOW_2XS},
        {.bg = EMP_WHITE, .shadow = EMP_SHADOW_XS},
        {.bg = EMP_WHITE, .shadow = EMP_SHADOW_SM},
        {.bg = EMP_WHITE, .shadow = EMP_SHADOW_MD, .radius = EMP_RADIUS_LG},
        {.bg = EMP_WHITE, .shadow = EMP_SHADOW_LG, .radius = EMP_RADIUS_LG},
        {.bg = EMP_WHITE, .shadow = EMP_SHADOW_XL, .radius = EMP_RADIUS_LG},
        {.bg = EMP_WHITE, .shadow = EMP_SHADOW_2XL, .radius = EMP_RADIUS_LG},
        {.bg = EMP_WHITE, .shadow = EMP_SHADOW_LG, .shadow_color = EMP_BLUE_500, .shadow_color.opacity = 50,
         .radius = EMP_RADIUS_LG},
        {.bg = EMP_WHITE, .shadow = EMP_SHADOW_NONE},
    };
    (void)clear_screen();
    add_boxes(styles, sizeof(styles) / sizeof(styles[0]), 3, 72, 44, 26);
    emp_check_image("style_shadow");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_background();
    check_space();
    check_lines();
    check_shape();
    check_shadow();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
