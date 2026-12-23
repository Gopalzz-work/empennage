/* Tools for tests of Empennage and of apps. */

#ifndef EMPENNAGE_TESTKIT_H
#define EMPENNAGE_TESTKIT_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Records a check. A check that is not true prints its description. */
void emp_check(bool passed, const char *description);

/* Returns the exit code for main: 0 if there was a minimum of one check and all checks passed. */
int emp_check_exit_code(void);

#ifdef __cplusplus
}
#endif

#endif
