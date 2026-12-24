/* An app starts and stops Empennage, more than one time. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

int main(void)
{
    emp_check(emp_stop() == EMP_ERROR_NOT_STARTED, "a stop before the start returns an error");

    emp_check(emp_start(NULL) == EMP_OK, "the first start succeeds");
    emp_check(lv_is_initialized(), "LVGL runs after the start");
    emp_check(emp_start(NULL) == EMP_ERROR_ALREADY_STARTED, "a second start returns an error");
    emp_check(emp_stop() == EMP_OK, "the stop succeeds");
    emp_check(!lv_is_initialized(), "LVGL does not run after the stop");

    emp_check(emp_start(NULL) == EMP_OK, "a start after a stop succeeds");
    emp_check(emp_stop() == EMP_OK, "the second stop succeeds");

    lv_init();
    emp_check(emp_start(NULL) == EMP_ERROR_ALREADY_STARTED, "a start fails if the app started LVGL");
    emp_check(emp_stop() == EMP_ERROR_NOT_STARTED, "Empennage does not stop the LVGL of the app");
    lv_deinit();

    return emp_check_exit_code();
}
