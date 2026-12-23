/* How a widget changes to a block: the time, the ease and the setting for reduced motion. */

#include "style_private.h"

#include <emp_internal/core.h>
#include <emp_internal/log.h>
#include <emp_internal/system.h>
#include <empennage/motion.h>

enum {
    DEFAULT_DURATION = 150,  /* milliseconds, as in Tailwind */
    TIME_MAX = 3600 * 1000   /* Each time in a transition is then far below the largest number of the clock. */
};

static emp_motion_t selected_motion;

bool emp_motion_is_reduced(void)
{
    return selected_motion == EMP_MOTION_REDUCED ||
           (selected_motion == EMP_MOTION_SYSTEM && emp_system_reduced_motion());
}

emp_result_t emp_motion_set(emp_motion_t motion)
{
    const emp_result_t result = emp_check_ui_call();
    if (result != EMP_OK) {
        return result;
    }
    if (motion != EMP_MOTION_SYSTEM && motion != EMP_MOTION_FULL && motion != EMP_MOTION_REDUCED) {
        emp_log(EMP_LOG_ERROR, "The number %d is not a value of emp_motion_t.", (int)motion);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    selected_motion = motion;
    if (emp_motion_is_reduced()) {
        emp_transition_stop_all();
    }
    return EMP_OK;
}

static uint32_t milliseconds_of(float value)
{
    const float time = emp_number(value);
    return time < (float)TIME_MAX ? (uint32_t)(time + 0.5f) : (uint32_t)TIME_MAX;
}

void emp_write_motion(const emp_style_values_t *values, emp_sheet_block_t *block)
{
    emp_block_motion_t *motion = &block->motion;
    motion->transition = values->transition != EMP_TRANSITION_UNSET ? values->transition : EMP_TRANSITION_NONE;
    motion->duration = values->duration != 0.0f ? milliseconds_of(values->duration) : (uint32_t)DEFAULT_DURATION;
    motion->delay = milliseconds_of(values->delay);
    motion->ease = values->ease != EMP_EASE_UNSET ? values->ease : EMP_EASE_IN_OUT;
    if (motion->duration + motion->delay == 0U) {
        motion->transition = EMP_TRANSITION_NONE;
    }
}

/* One coordinate of a cubic Bezier curve from 0 to 1. first and second are its control points. */
static float bezier(float first, float second, float position)
{
    const float rest = 1.0f - position;
    return 3.0f * rest * rest * position * first + 3.0f * rest * position * position * second +
           position * position * position;
}

float emp_ease(emp_ease_t ease, float time)
{
    /* cubic-bezier(x1, y1, x2, y2) of Tailwind CSS. For all curves, y1 is 0 and y2 is 1. */
    static const float x1[] = {[EMP_EASE_IN] = 0.4f, [EMP_EASE_OUT] = 0.0f, [EMP_EASE_IN_OUT] = 0.4f};
    static const float x2[] = {[EMP_EASE_IN] = 1.0f, [EMP_EASE_OUT] = 0.2f, [EMP_EASE_IN_OUT] = 0.2f};
    if (ease < EMP_EASE_IN || ease > EMP_EASE_IN_OUT || time <= 0.0f || time >= 1.0f) {
        return time;
    }
    /* The time is the x coordinate, and it increases along the curve. Each step halves the range of the position. */
    float low = 0.0f;
    float high = 1.0f;
    for (int i = 0; i < 16; i++) {
        const float middle = (low + high) / 2.0f;
        if (bezier(x1[ease], x2[ease], middle) < time) {
            low = middle;
        } else {
            high = middle;
        }
    }
    return bezier(0.0f, 1.0f, (low + high) / 2.0f);
}
