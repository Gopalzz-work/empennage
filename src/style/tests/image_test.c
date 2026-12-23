#include "image_test.h"

#include <empennage/testkit.h>

lv_obj_t *clear_screen(void)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_clean(screen);
    lv_obj_remove_style_all(screen);
    static const emp_style_t page = {.bg = EMP_ZINC_100};
    emp_check(emp_style_apply(screen, &page) == EMP_OK, "the screen accepts a style");
    return screen;
}

lv_obj_t *add_box(lv_obj_t *parent, const emp_style_t *style, int32_t x, int32_t y, int32_t width, int32_t height)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_scrollable(box, false);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, width, height);
    emp_check(emp_style_apply(box, style) == EMP_OK, "the box accepts the style");
    return box;
}
