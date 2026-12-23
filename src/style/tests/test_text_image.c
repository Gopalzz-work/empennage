/* The fields of text. This image is separate, because a new font changes it. */

#include "image_test.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

static void add_text(lv_obj_t *parent, const char *text, const emp_style_t *style, int32_t x, int32_t y)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text_static(label, text);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, 140);
    emp_check(emp_style_apply(label, style) == EMP_OK, "the label accepts the style");
}

static void check_text(void)
{
    static const emp_style_t card = {.bg = EMP_CARD, .text_color = EMP_BLUE_700, .text_size = EMP_TEXT_SM};
    static const emp_style_t styles[] = {
        {.weight = EMP_WEIGHT_BOLD},
        {.text_size = EMP_TEXT_XL, .text_color = EMP_FOREGROUND},
        {.text_align = EMP_TEXT_CENTER, .leading = EMP_LEADING_NONE},
        {.text_align = EMP_TEXT_RIGHT, .leading = EMP_LEADING_LOOSE},
        {.decoration = EMP_UNDERLINE, .tracking = EMP_TRACKING_WIDEST},
        {.decoration = EMP_LINE_THROUGH, .text_color = EMP_DANGER, .text_color.opacity = 50, .font = EMP_FONT_MONO},
    };
    lv_obj_t *box = add_box(clear_screen(), &card, 8, 8, 304, 224);
    for (size_t i = 0; i < sizeof(styles) / sizeof(styles[0]); i++) {
        add_text(box, "Save the file\nand close it", &styles[i], 8 + (int32_t)(i % 2) * 148, 8 + (int32_t)(i / 2) * 72);
    }
    emp_check_image("style_text");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_text();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
