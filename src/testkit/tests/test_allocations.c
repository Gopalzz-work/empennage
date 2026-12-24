/* A test can count the allocations of a frame. */

#include <empennage/testkit.h>
#include <lvgl.h>

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    lv_obj_t *button = lv_button_create(emp_test_screen());
    emp_check(emp_test_run(100) == EMP_OK, "the app draws the first frames");

    uint64_t count = emp_test_allocation_count();
    emp_check(emp_test_run(1000) == EMP_OK, "the app runs without a change");
    emp_check(emp_test_allocation_count() == count, "an idle app allocates no memory");

    (void)lv_label_create(button);
    emp_check(emp_test_allocation_count() > count, "the test sees the allocations of a new widget");

    count = emp_test_allocation_count();
    const uint64_t own_count = emp_test_own_allocation_count();
    lv_free(lv_malloc(100));
    emp_check(emp_test_allocation_count() == count + 1U, "each allocation counts one time");
    emp_check(emp_test_own_allocation_count() == own_count, "a test can count without the allocations of LVGL");

    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
