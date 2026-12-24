/* The app adds LVGL widgets to the Tab order: in a window, in a dialog, and behind an open dialog. */

#include "dialog_tools.h"

static lv_obj_t *add_plain_button(lv_obj_t *parent)
{
    lv_obj_t *button = lv_button_create(parent);
    emp_check(emp_focus_join(button) == EMP_OK, "an LVGL button joins the Tab order");
    return button;
}

static bool has_ring(const lv_obj_t *widget)
{
    return lv_obj_has_state(widget, LV_STATE_FOCUS_KEY);
}

int main(void)
{
    emp_check(emp_focus_join(NULL) == EMP_ERROR_NOT_STARTED, "the function needs a running app");
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    emp_check(emp_focus_join(NULL) == EMP_ERROR_INVALID_ARGUMENT, "the function needs a widget");

    lv_obj_t *first = add_plain_button(emp_test_screen());
    lv_obj_t *second = add_plain_button(emp_test_screen());
    press(LV_KEY_NEXT, 0);
    emp_check(has_ring(first) || has_ring(second), "Tab goes to an LVGL button");

    lv_obj_t *dialog = emp_dialog_create(emp_test_screen(), &(emp_dialog_desc_t){.title = "Dialog"});
    lv_obj_t *third = add_plain_button(emp_dialog_content(dialog));
    lv_obj_t *fourth = add_plain_button(emp_dialog_content(dialog));
    lv_obj_t *behind = add_plain_button(emp_test_screen());
    lv_obj_t *component = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Behind"});
    unsigned int rings = 0;
    for (int i = 0; i < 6; i++) {
        press(LV_KEY_NEXT, 0);
        rings += has_ring(third) || has_ring(fourth) ? 1U : 0U;
        emp_check(!has_ring(behind) && !has_ring(component), "a new widget behind the dialog gets no focus");
    }
    emp_check(rings == 6U, "Tab stays on the two buttons in the dialog");

    emp_check(emp_dialog_close(dialog) == EMP_OK, "the dialog closes");
    bool reached[2] = {false, false};
    for (int i = 0; i < 4; i++) {
        press(LV_KEY_NEXT, 0);
        reached[0] = reached[0] || has_ring(behind);
        reached[1] = reached[1] || has_ring(component);
    }
    emp_check(reached[0] && reached[1], "Tab reaches the new widgets after the dialog closes");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
