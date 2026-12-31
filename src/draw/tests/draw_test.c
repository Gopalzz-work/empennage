#include "draw_test.h"

#include <empennage/testkit.h>

static void set_background(lv_obj_t *widget)
{
    lv_obj_remove_style_all(widget);
    lv_obj_set_scrollable(widget, false);
    lv_obj_set_style_bg_color(widget, lv_color_hex(0xF4F4F5), 0);
    lv_obj_set_style_bg_opa(widget, LV_OPA_COVER, 0);
}

void start_test(int32_t width, int32_t height)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = width, .height = height}) == EMP_OK, "the test app starts");
    set_background(emp_test_screen());
}

lv_point_precise_t point_at(int32_t x, int32_t y)
{
    return (lv_point_precise_t){(lv_value_precise_t)x, (lv_value_precise_t)y};
}

lv_obj_t *start_drawing(lv_event_cb_t draw, void *user_data)
{
    lv_obj_clean(emp_test_screen());
    lv_obj_t *canvas = lv_obj_create(emp_test_screen());
    set_background(canvas);
    lv_obj_set_size(canvas, lv_pct(100), lv_pct(100));
    emp_check(lv_obj_add_event_cb(canvas, draw, LV_EVENT_DRAW_MAIN_END, user_data) != NULL, "the test draws the items");
    return canvas;
}

int stop_test(void)
{
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
