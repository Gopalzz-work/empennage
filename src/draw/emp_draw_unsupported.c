/* Reports what the Vulkan renderer cannot draw. */

#include "draw_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/log.h>
#include <emp_internal/render_driver.h>

#ifndef NDEBUG

enum { REASONS_MAX = 32 /* The sources have fewer calls with a different reason. */ };

static const char *reported[REASONS_MAX]; /* the reasons that are in the log already */
static size_t reported_count;

void emp_draw_unsupported_start(void)
{
    reported_count = 0;
}

void emp_draw_unsupported(const char *reason)
{
    for (size_t i = 0; i < reported_count; i++) {
        if (reported[i] == reason) {
            return;
        }
    }
    emp_assert(reported_count < REASONS_MAX, "The table has space for each reason.");
    if (reported_count < REASONS_MAX) {
        reported[reported_count] = reason;
        reported_count++;
        emp_log(EMP_LOG_ERROR, EMP_UNSUPPORTED_PREFIX "%s", reason);
    }
}

#else

void emp_draw_unsupported_start(void)
{
}

void emp_draw_unsupported(const char *reason)
{
    (void)reason;
}

#endif
