/* The app of the README shows a styled button, and the button reacts to a click. */

#include "run_example.h"

#include <string.h>

#include "../fetch_content/main.c"

#undef main

static void check_app(lv_obj_t *root)
{
    lv_obj_t *button = lv_obj_get_child(root, 0);
    emp_check(app_config.renderer == EMP_RENDERER_SOFTWARE, "the small app selects the software renderer");
    emp_check_image("hello");
    emp_check(emp_test_click(button) == EMP_OK && emp_test_run(1000) == EMP_OK, "the user clicks the button");
    emp_check(strcmp(emp_accessibility_name(button), "Saved") == 0, "the button shows the new text");
}

int main(void)
{
    emp_check(run_example() == EXIT_SUCCESS, "the app ends without an error");
    return emp_check_exit_code();
}
