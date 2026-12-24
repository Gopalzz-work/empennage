/* The exit code tells CTest the result: passed, failed or skipped. The checks here are the subject of the test, thus
 * main compares the exit codes itself. */

#include <empennage/testkit.h>
#include <stdlib.h>

int main(void)
{
    const bool nothing_checked = emp_check_exit_code() == EXIT_FAILURE;
    emp_check(true, "a passed check");
    const bool passed = emp_check_exit_code() == EXIT_SUCCESS;
    emp_check_skip("this test examines the skip function");
    const bool skipped = emp_check_exit_code() == 77;
    emp_check(false, "this failure is intentional");
    const bool failed = emp_check_exit_code() == EXIT_FAILURE;
    return nothing_checked && passed && skipped && failed ? EXIT_SUCCESS : EXIT_FAILURE;
}
