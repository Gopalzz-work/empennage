#include <empennage/testkit.h>

#include <stdio.h>
#include <stdlib.h>

enum { EXIT_SKIPPED = 77 }; /* emp_add_test gives this number to CTest. */

static unsigned int passed_count;
static unsigned int failed_count;
static bool skipped;

void emp_check(bool passed, const char *description)
{
    if (passed) {
        passed_count++;
        return;
    }
    failed_count++;
    (void)fprintf(stderr, "FAILED: %s\n", description);
}

void emp_check_skip(const char *reason)
{
    skipped = true;
    (void)fprintf(stderr, "SKIPPED: %s\n", reason);
}

int emp_check_exit_code(void)
{
    if (failed_count > 0U) {
        return EXIT_FAILURE;
    }
    if (skipped) {
        return EXIT_SKIPPED;
    }
    return passed_count > 0U ? EXIT_SUCCESS : EXIT_FAILURE;
}
