/* The switch: the checks of toggle_checks.h for its public functions. */

#include "toggle_checks.h"

#include <empennage/switch.h>
#include <empennage/testkit.h>
#include <stddef.h>

static lv_obj_t *create(lv_obj_t *parent, const toggle_desc_t *desc)
{
    if (desc == NULL) {
        return emp_switch_create(parent, NULL);
    }
    return emp_switch_create(parent, &(emp_switch_desc_t){
                                       .text = desc->text,
                                       .size = desc->size,
                                       .on = desc->on,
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

/* The first child is the track of a switch that is off, and the second child is the other track. */
static void check_part_styles(void)
{
    static const emp_style_t track = {.bg = EMP_RGB(0x000001), .w = 20};
    static const emp_style_t on_track = {.bg = EMP_RGB(0x000002)};
    static const emp_style_t knob = {.bg = EMP_RGB(0x000003)};
    static const emp_style_t wrong = {.name = "wrong", .pad = -1};
    lv_obj_t *screen = emp_test_screen();
    lv_obj_t *widget = emp_switch_create(
        screen,
        &(emp_switch_desc_t){.text = "Go", .track_style = &track, .on_track_style = &on_track, .knob_style = &knob});
    emp_check(widget != NULL && emp_test_run(0) == EMP_OK, "the app creates a switch with its own parts");
    const lv_obj_t *off = lv_obj_get_child(widget, 0);
    const lv_obj_t *on = lv_obj_get_child(widget, 1);
    emp_check(background(off) == 1U && background(on) == 2U, "each track has its own color");
    emp_check(lv_obj_get_width(off) == 80, "track_style is stronger than the size of the switch");
    emp_check(background(lv_obj_get_child(off, 0)) == 3U && background(lv_obj_get_child(on, 0)) == 3U,
              "knob_style is for both knobs");
    lv_obj_delete(widget);
    emp_check(emp_switch_create(screen, &(emp_switch_desc_t){.text = "Go", .knob_style = &wrong}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a wrong style of a knob is an error");
}

int main(void)
{
    static const toggle_api_t api = {
        .image = "switch_changed",
        .role = EMP_ROLE_SWITCH,
        .create = create,
        .set = emp_switch_set_on,
        .is_on = emp_switch_is_on,
    };
    check_toggle(&api);
    check_toggle_input(&api);
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_part_styles();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
