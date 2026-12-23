#include <empennage/testkit.h>

#include <stdio.h>
#include <stdlib.h>

static unsigned int passed_count;
static unsigned int failed_count;

void emp_check(bool passed, const char *description)
{
    if (passed) {
        passed_count++;
        return;
    }
    failed_count++;
    (void)fprintf(stderr, "FAILED: %s\n", description);
}

int emp_check_exit_code(void)
{
    return (failed_count == 0U && passed_count > 0U) ? EXIT_SUCCESS : EXIT_FAILURE;
}
