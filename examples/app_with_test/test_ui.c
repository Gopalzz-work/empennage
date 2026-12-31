/* The user clicks the button, and the label then shows the new text. */

#include "ui.h"

#include <empennage/testkit.h>
#include <string.h>

static void check_save(void)
{
    lv_obj_t *label = lv_obj_get_child(emp_test_screen(), 0);
    lv_obj_t *button = lv_obj_get_child(emp_test_screen(), 1);
    emp_check(emp_test_run(100) == EMP_OK, "the app shows its UI");
    emp_check(strcmp(emp_accessibility_name(label), "Not saved") == 0, "the label has its first text");

    emp_check(emp_test_click(button) == EMP_OK && emp_test_run(1000) == EMP_OK, "the user clicks the button");
    emp_check(strcmp(emp_accessibility_name(label), "Saved") == 0, "the label has the new text");
    emp_check_image("saved");
}

int main(void)
{
    const emp_test_desc_t desc = {.width = 320, .height = 200};
    const bool started = emp_test_start(&desc) == EMP_OK && create_ui(emp_test_screen()) == EMP_OK;
    emp_check(started, "the app starts");
    if (started) {
        check_save();
    }
    emp_check(emp_test_stop() == EMP_OK, "the app stops");
    return emp_check_exit_code();
}
