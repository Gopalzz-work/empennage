/* The software renderer draws equal images with each compiler. The image contains the parts of LVGL that calculate the
 * most: gradients, shadows, round corners, arcs, lines, turned layers, opacity and text. */

#include <empennage/testkit.h>
#include <lvgl.h>

static lv_obj_t *make_box(int32_t x, int32_t y)
{
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, 80, 60);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(box, lv_color_hex(0x3B82F6), 0);
    return box;
}

static void draw_boxes(void)
{
    lv_obj_t *shadow = make_box(20, 20);
    lv_obj_set_style_radius(shadow, 13, 0);
    lv_obj_set_style_shadow_width(shadow, 15, 0);
    lv_obj_set_style_shadow_offset_y(shadow, 4, 0);
    lv_obj_set_style_shadow_opa(shadow, LV_OPA_50, 0);

    lv_obj_t *gradient = make_box(120, 20);
    lv_obj_set_style_bg_grad_color(gradient, lv_color_hex(0xF59E0B), 0);
    lv_obj_set_style_bg_grad_dir(gradient, LV_GRAD_DIR_HOR, 0);
    lv_obj_set_style_border_width(gradient, 3, 0);
    lv_obj_set_style_radius(gradient, 8, 0);

    lv_obj_t *turned = make_box(220, 20);
    lv_obj_set_style_transform_pivot_x(turned, 40, 0);
    lv_obj_set_style_transform_pivot_y(turned, 30, 0);
    lv_obj_set_style_transform_rotation(turned, 150, 0);
    lv_obj_t *label = lv_label_create(turned);
    lv_label_set_text(label, "Turned");
    lv_obj_center(label);

    lv_obj_t *transparent = make_box(60, 60);
    lv_obj_set_style_bg_color(transparent, lv_color_hex(0xEF4444), 0);
    lv_obj_set_style_opa(transparent, LV_OPA_50, 0);
    lv_obj_set_style_radius(transparent, LV_RADIUS_CIRCLE, 0);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    draw_boxes();

    lv_obj_t *arc = lv_arc_create(emp_test_screen());
    lv_obj_set_pos(arc, 20, 130);
    lv_obj_set_size(arc, 90, 90);
    lv_arc_set_value(arc, 70);

    static const lv_point_precise_t points[] = {{0, 0}, {60, 25}, {90, 5}};
    lv_obj_t *line = lv_line_create(emp_test_screen());
    lv_line_set_points(line, points, sizeof(points) / sizeof(points[0]));
    lv_obj_set_style_line_width(line, 5, 0);
    lv_obj_set_style_line_rounded(line, true, 0);
    lv_obj_set_pos(line, 130, 140);

    lv_obj_t *label = lv_label_create(emp_test_screen());
    lv_label_set_text(label, "Quick brown fox 0123");
    lv_obj_set_pos(label, 130, 190);

    emp_check_image("drawing");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
