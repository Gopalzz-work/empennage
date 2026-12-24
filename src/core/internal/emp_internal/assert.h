/* Assertions for invariants. An error of the app is not an assertion: return an error code. */

#ifndef EMP_INTERNAL_ASSERT_H
#define EMP_INTERNAL_ASSERT_H

#include <stdbool.h>

typedef void (*emp_assert_fn_t)(const char *message);

/* If the condition is false, a debug build writes the message to the log and stops the program.
 * A release build (NDEBUG) does nothing, thus the caller must also handle the false condition. */
void emp_assert(bool condition, const char *message);

/* For tests: calls fn in place of the log and the program stop. NULL selects the default. */
void emp_assert_set(emp_assert_fn_t fn);

#endif
