/* The tolerance of the image compare accepts no visible change. The failures are the subject of the test, thus main
 * examines the exit code and the saved images itself. */

#include "image_files.h"

#include <empennage/testkit.h>
#include <lvgl.h>
#include <stdio.h>

static bool all_correct = true;

static void expect(bool correct, const char *description)
{
    if (!correct) {
        (void)fprintf(stderr, "WRONG: %s\n", description);
        all_correct = false;
    }
}

/* Compares the image. emp_check_image removes the images of an earlier failure first. */
static bool image_passes(void)
{
    emp_check_image("small_change");
    const bool has_actual = has_image_file("small_change", "actual");
    const bool has_expected = has_image_file("small_change", "expected");
    const bool has_difference = has_image_file("small_change", "difference");
    expect(has_actual == has_expected && has_actual == has_difference, "a failure saves all three images");
    return !has_difference;
}

/* The golden image has a blue box of 32 x 24 pixels at 16, 12 on a white background. */
static lv_obj_t *make_box(void)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_remove_style_all(screen);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0xFFFFFF), 0);
    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_remove_style_all(box);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(box, lv_color_hex(0x3B82F6), 0);
    lv_obj_set_pos(box, 16, 12);
    lv_obj_set_size(box, 32, 24);
    return box;
}

int main(void)
{
    const emp_test_desc_t desc = {.config.renderer = EMP_RENDERER_SOFTWARE, .width = 64, .height = 48};
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    lv_obj_t *box = make_box();
    expect(image_passes(), "an equal image passes");
    lv_obj_set_style_bg_color(box, lv_color_hex(0x3D80F8), 0);
    expect(image_passes(), "a difference of 2 in each color channel passes");
    expect(emp_check_exit_code() == 0, "no check failed yet");

    lv_obj_set_style_bg_color(box, lv_color_hex(0x3E82F6), 0);
    expect(!image_passes(), "a difference of 3 in one color channel fails");
    expect(emp_check_exit_code() != 0, "the failure changes the exit code");
    lv_obj_set_style_bg_color(box, lv_color_hex(0x3B82F6), 0);
    expect(image_passes(), "the box has its color again");

    lv_obj_set_x(box, 17);
    expect(!image_passes(), "a move of one pixel fails");
    lv_obj_set_x(box, 16);

    lv_obj_t *dot = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(dot);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(dot, lv_color_hex(0xF8FAFC), 0);
    lv_obj_set_size(dot, 1, 1);
    expect(!image_passes(), "one light gray pixel on the white background fails");
    lv_obj_delete(dot);

    expect(emp_test_resize(64, 49) == EMP_OK, "the size of the window changes");
    expect(!image_passes(), "a different size fails");
    expect(emp_test_resize(64, 48) == EMP_OK, "the size of the window changes back");
    expect(image_passes(), "the first image passes again");

    expect(emp_test_stop() == EMP_OK, "the test app stops");
    return all_correct ? 0 : 1;
}
