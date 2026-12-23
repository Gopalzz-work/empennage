/* The renderer draws one colored box. */

#include <empennage/testkit.h>
#include <lvgl.h>

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");

    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, 60, 50);
    lv_obj_set_size(box, 200, 120);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(box, lv_color_hex(0x3B82F6), 0);
    emp_check_image("box");

    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
