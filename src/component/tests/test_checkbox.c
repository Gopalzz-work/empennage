/* The checkbox: the checks of toggle_checks.h for its public functions. */

#include "toggle_checks.h"

#include <empennage/checkbox.h>
#include <empennage/testkit.h>
#include <stddef.h>

static lv_obj_t *create(lv_obj_t *parent, const toggle_desc_t *desc)
{
    if (desc == NULL) {
        return emp_checkbox_create(parent, NULL);
    }
    return emp_checkbox_create(parent, &(emp_checkbox_desc_t){
                                       .text = desc->text,
                                       .size = desc->size,
                                       .checked = desc->on,
                                       .disabled = desc->disabled,
                                       .on_change = desc->on_change,
                                       .style = desc->style,
                                       .accessible_name = desc->accessible_name,
                                       .user_data = desc->user_data,
                                   });
}

static uint32_t background(const lv_obj_t *widget)
{
    return lv_color_to_u32(lv_obj_get_style_bg_color(widget, LV_PART_MAIN)) & 0xFFFFFFU;
}

/* The first child is the box of a checkbox that is not checked, and the second child is the other box. */
static void check_part_styles(void)
{
    static const emp_style_t box = {.radius = EMP_RADIUS_NONE, .bg = EMP_RGB(0x000001)};
    static const emp_style_t checked_box = {.bg = EMP_RGB(0x000002), .hover = {.bg = EMP_RGB(0x000003)}};
    static const emp_style_t wrong = {.name = "wrong", .pad = -1};
    lv_obj_t *screen = emp_test_screen();
    lv_obj_t *checkbox = emp_checkbox_create(
        screen, &(emp_checkbox_desc_t){.text = "Go", .box_style = &box, .checked_box_style = &checked_box});
    emp_check(checkbox != NULL, "the app creates a checkbox with its own box");
    const lv_obj_t *off = lv_obj_get_child(checkbox, 0);
    const lv_obj_t *on = lv_obj_get_child(checkbox, 1);
    emp_check(background(off) == 1U && background(on) == 2U && background(checkbox) != 1U,
              "each box has its own color, and the row does not change");
    emp_check(lv_obj_get_style_radius(off, LV_PART_MAIN) == 0 && lv_obj_get_style_radius(on, LV_PART_MAIN) == 0,
              "box_style is for both boxes");
    lv_obj_add_state(checkbox, LV_STATE_HOVERED);
    emp_check(emp_test_run(1000) == EMP_OK && background(on) == 3U, "the box follows the states of the checkbox");
    lv_obj_delete(checkbox);
    emp_check(emp_checkbox_create(screen, &(emp_checkbox_desc_t){.text = "Go", .box_style = &wrong}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_checkbox_create(screen, &(emp_checkbox_desc_t){.text = "Go", .checked_box_style = &wrong}) ==
                      NULL,
              "a wrong style of a box is an error");
}

int main(void)
{
    static const toggle_api_t api = {
        .image = "checkbox_changed",
        .role = EMP_ROLE_CHECKBOX,
        .create = create,
        .set = emp_checkbox_set_checked,
        .is_on = emp_checkbox_is_checked,
    };
    check_toggle(&api);
    check_toggle_input(&api);
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_part_styles();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
