#include <emp_internal/assert.h>
#include <emp_internal/log.h>

#include <stddef.h>
#include <stdlib.h>

static void stop_program(const char *message)
{
    emp_log(EMP_LOG_ERROR, "Assertion failed: %s", message);
    abort();
}

static emp_assert_fn_t assert_fn = stop_program;

void emp_assert_set(emp_assert_fn_t fn)
{
    assert_fn = fn != NULL ? fn : stop_program;
}

void emp_assert(bool condition, const char *message)
{
#ifdef NDEBUG
    (void)condition;
    (void)message;
#else
    if (!condition) {
        assert_fn(message);
    }
#endif
}
