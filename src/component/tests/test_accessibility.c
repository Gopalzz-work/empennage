/* An app stores a role and a name for its own widgets. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <string.h>

int main(void)
{
    emp_check(emp_accessibility_set(NULL, EMP_ROLE_BUTTON, "x") == EMP_ERROR_NOT_STARTED, "the app must run");
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 32, .height = 32}) == EMP_OK, "the test app starts");
    lv_obj_t *image = lv_obj_create(emp_test_screen());
    emp_check(emp_accessibility_role(image) == EMP_ROLE_NONE && strcmp(emp_accessibility_name(image), "") == 0,
              "a widget has no role and no name at the start");

    char name[] = "Close the plan";
    emp_check(emp_accessibility_set(image, EMP_ROLE_BUTTON, name) == EMP_OK, "a widget accepts a role and a name");
    name[0] = 'x';
    emp_check(emp_accessibility_role(image) == EMP_ROLE_BUTTON &&
                  strcmp(emp_accessibility_name(image), "Close the plan") == 0,
              "the function copies the name");
    emp_check(emp_accessibility_set(image, EMP_ROLE_TEXT, emp_accessibility_name(image) + 6) == EMP_OK &&
                  emp_accessibility_role(image) == EMP_ROLE_TEXT &&
                  strcmp(emp_accessibility_name(image), "the plan") == 0,
              "the new name can be a part of the old one");
    emp_check(emp_accessibility_set(image, EMP_ROLE_TEXT, NULL) == EMP_OK &&
                  strcmp(emp_accessibility_name(image), "") == 0,
              "a widget can lose its name");
    emp_check(emp_accessibility_set(NULL, EMP_ROLE_TEXT, "x") == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_accessibility_set(image, (emp_role_t)99, "x") == EMP_ERROR_INVALID_ARGUMENT,
              "a missing widget and a wrong role are errors");
    emp_check(emp_accessibility_role(NULL) == EMP_ROLE_NONE && strcmp(emp_accessibility_name(NULL), "") == 0,
              "no widget has no role and no name");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
