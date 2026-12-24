/* A missing golden image must not pass. The failure is the subject of the test, thus main compares the exit codes
 * itself. */

#include "image_files.h"

#include <empennage/testkit.h>

int main(void)
{
    const emp_test_desc_t desc = {.config.renderer = EMP_RENDERER_SOFTWARE, .width = 64, .height = 48};
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    const bool passed_before = emp_check_exit_code() == 0;

    emp_check_image("this_image_does_not_exist");
    const bool failed_after = emp_check_exit_code() != 0;
    const bool saved = has_image_file("this_image_does_not_exist", "actual");
    const bool stopped = emp_test_stop() == EMP_OK;
    return passed_before && failed_after && saved && stopped ? 0 : 1;
}
