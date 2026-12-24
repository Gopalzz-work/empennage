/* The counter app counts and changes its theme. */

#include "run_example.h"

#include <string.h>

#include "../subdirectory/main.c"

#undef main

static bool click(lv_obj_t *widget)
{
    return emp_test_click(widget) == EMP_OK && emp_test_run(1000) == EMP_OK;
}

static void check_app(lv_obj_t *root)
{
    lv_obj_t *box = lv_obj_get_child(root, 0);
    const lv_obj_t *value = lv_obj_get_child(box, 0);
    const lv_obj_t *buttons = lv_obj_get_child(box, 1);
    emp_check_image("counter_light");
    emp_check(click(lv_obj_get_child(buttons, 1)) && click(lv_obj_get_child(buttons, 1)), "the user adds 2");
    emp_check(strcmp(emp_accessibility_name(value), "2") == 0, "the label shows 2");
    emp_check(click(lv_obj_get_child(buttons, 0)), "the user subtracts 1");
    emp_check(strcmp(emp_accessibility_name(value), "1") == 0, "the label shows 1");
    emp_check(click(lv_obj_get_child(box, 2)), "the user selects the dark theme");
    emp_check_image("counter_dark");
}

int main(void)
{
    emp_check(run_example() == EXIT_SUCCESS, "the app ends without an error");
    return emp_check_exit_code();
}
