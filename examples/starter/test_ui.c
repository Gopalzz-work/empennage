/* The user saves a contact with the form. */

#include "ui.h"

#include <empennage/testkit.h>

static bool shows(const char *text)
{
    return emp_test_find(emp_test_screen(), EMP_ROLE_TEXT, text) != NULL;
}

static void check_form(void)
{
    lv_obj_t *name = emp_test_find(emp_test_screen(), EMP_ROLE_TEXT_INPUT, "Name");
    lv_obj_t *email = emp_test_find(emp_test_screen(), EMP_ROLE_TEXT_INPUT, "Email");
    lv_obj_t *save = emp_test_find(emp_test_screen(), EMP_ROLE_BUTTON, "Save");
    emp_check(emp_test_run(100) == EMP_OK, "the app shows its UI");
    emp_check(name != NULL && email != NULL && save != NULL, "the form has two inputs and a button");

    emp_check(emp_test_click(save) == EMP_OK && emp_test_run(100) == EMP_OK, "the user saves an empty form");
    emp_check(shows("Write a name and an email address."), "the form asks for the texts");

    emp_check(emp_test_click(name) == EMP_OK && emp_test_text("Ada") == EMP_OK, "the user writes a name");
    emp_check(emp_test_click(email) == EMP_OK && emp_test_text("ada@example.com") == EMP_OK, "the user writes an address");
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && emp_test_run(1000) == EMP_OK, "the user presses Enter");
    emp_check(shows("Saved Ada, ada@example.com."), "the form shows the result");
    emp_check_image("saved");
}

int main(void)
{
    const emp_test_desc_t desc = {.width = 360, .height = 320};
    const bool started = emp_test_start(&desc) == EMP_OK && create_ui(emp_test_screen()) == EMP_OK;
    emp_check(started, "the app starts");
    if (started) {
        check_form();
    }
    emp_check(emp_test_stop() == EMP_OK, "the app stops");
    return emp_check_exit_code();
}
