/* The fields that need a layer: LVGL draws the widget and its children into a separate image first. */

#include "image_test.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

static void check_clip(void)
{
    static const emp_style_t clips[] = {{.bg = EMP_WHITE, .radius = EMP_RADIUS_2XL, .clip = EMP_CLIP_SQUARE},
                                        {.bg = EMP_WHITE, .radius = EMP_RADIUS_2XL, .clip = EMP_CLIP_ROUNDED}};
    static const emp_style_t bar = {.bg = EMP_ZINC_800};
    lv_obj_t *screen = clear_screen();
    for (size_t i = 0; i < sizeof(clips) / sizeof(clips[0]); i++) {
        lv_obj_t *box = add_box(screen, &clips[i], 20 + (int32_t)i * 150, 20, 130, 96);
        (void)add_box(box, &bar, 0, 0, 130, 24);
    }
    emp_check_image("style_clip");
}

static void check_effects(void)
{
    static const emp_style_t groups[] = {{.bg = EMP_BLUE_500}, {.bg = EMP_BLUE_500, .opacity = 50}, {.opacity = 25}};
    static const emp_style_t child = {.bg = EMP_ZINC_900};
    static const emp_style_t stripes[] = {{.bg = EMP_RED_500}, {.bg = EMP_WHITE}};
    static const emp_style_t glass[] = {{.bg = EMP_WHITE, .bg.opacity = 20, .backdrop_blur = EMP_BLUR_NONE},
                                        {.bg = EMP_WHITE, .bg.opacity = 20, .backdrop_blur = EMP_BLUR_SM},
                                        {.bg = EMP_WHITE, .bg.opacity = 20, .backdrop_blur = EMP_BLUR_XL}};
    lv_obj_t *screen = clear_screen();
    for (size_t i = 0; i < sizeof(groups) / sizeof(groups[0]); i++) {
        lv_obj_t *group = add_box(screen, &groups[i], 12 + (int32_t)i * 100, 12, 88, 80);
        (void)add_box(group, &child, 8, 8, 48, 40);
        (void)add_box(group, &stripes[0], 32, 28, 48, 40);
    }
    for (int32_t i = 0; i < 20; i++) {
        (void)add_box(screen, &stripes[i % 2], i * 16, 104, 16, 136);
    }
    for (size_t i = 0; i < sizeof(glass) / sizeof(glass[0]); i++) {
        (void)add_box(screen, &glass[i], 12 + (int32_t)i * 100, 128, 88, 88);
    }
    emp_check_image("style_effects");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_clip();
    check_effects();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
