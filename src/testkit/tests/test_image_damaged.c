/* A golden image that is not a PNG file, and a wrong name, must not pass. */

#include <empennage/testkit.h>

int main(void)
{
    const emp_test_desc_t desc = {.config.renderer = EMP_RENDERER_SOFTWARE, .width = 64, .height = 48};
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    const bool passed_before = emp_check_exit_code() == 0;
    emp_check_image("damaged");
    const bool failed_after = emp_check_exit_code() != 0;
    const bool stopped = emp_test_stop() == EMP_OK;
    return passed_before && failed_after && stopped ? 0 : 1;
}
