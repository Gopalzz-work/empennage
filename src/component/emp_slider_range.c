/* The numbers of a slider. 0.1 is not exact in binary, thus a sum of steps has an error: 0.1 + 0.2 is not 0.3. This file
 * calculates each value from the index of its step, with only one rounding. */

#include "slider_range.h"

#include <float.h>
#include <math.h>
#include <stdbool.h>

/* A double has 15 exact decimal digits. */
#define DIGITS_LIMIT 1e15

/* The largest power of ten that is exact in a double is 1e22. */
enum { SCALE_DIGITS_MAX = 22 };

/* A step must change each value of the range by much more than the rounding error of the value. */
#define STEPS_LIMIT 1e14

/* Returns true if number * scale is a whole number, and whole / scale gives the same number again. */
static bool scale_number(double number, double scale, double *whole)
{
    *whole = rint(number * scale);
    return fabs(*whole) <= DIGITS_LIMIT && fabs(*whole / scale - number) <= 0.0;
}

/* Finds the smallest power of ten that makes min and step whole numbers, for example 10 for 0.1. The division of two exact
 * numbers then gives the double that is nearest to the decimal number. */
static void find_scale(emp_slider_range_t *range)
{
    double scale = 1.0;
    for (int digits = 0; digits <= SCALE_DIGITS_MAX && fabs(range->max) * scale <= DIGITS_LIMIT; digits++) {
        if (scale_number(range->min, scale, &range->scaled_min) &&
            scale_number(range->step, scale, &range->scaled_step)) {
            range->scale = scale;
            return;
        }
        scale *= 10.0;
    }
}

static void count_scaled_steps(emp_slider_range_t *range)
{
    double scaled_max = rint(range->max * range->scale);
    if (scaled_max / range->scale > range->max) {
        scaled_max -= 1.0;
    }
    range->count = floor((scaled_max - range->scaled_min) / range->scaled_step);
    range->last = emp_slider_range_value(range, range->count);
}

/* The two divisions prevent an overflow of max - min. Their rounding errors must not remove the last step. */
static void count_steps(emp_slider_range_t *range)
{
    const double steps = range->max / range->step - range->min / range->step;
    const double largest = fmax(fabs(range->min), fabs(range->max)) / range->step;
    const double tolerance = 1e-9 + 4.0 * DBL_EPSILON * largest;
    range->count = floor(steps + tolerance);
    range->last = range->max;
    if (steps - range->count > tolerance) {
        range->last = fmin(fma(range->count, range->step, range->min), range->max);
    }
}

const char *emp_slider_range_start(emp_slider_range_t *range, double min, double max, double step)
{
    if (!isfinite(min) || !isfinite(max) || !isfinite(step)) {
        return "min, max and step must be finite numbers";
    }
    if (max <= min) {
        return "max must be above min";
    }
    if (step <= 0.0) {
        return "step must not be negative";
    }
    if (fmax(fabs(min), fabs(max)) / step > STEPS_LIMIT) {
        return "step is too small for min and max";
    }
    *range = (emp_slider_range_t){.min = min, .max = max, .step = step};
    find_scale(range);
    if (range->scale > 0.0) {
        count_scaled_steps(range);
    } else {
        count_steps(range);
    }
    return range->count < 1.0 ? "step must not be larger than max - min" : (const char *)0;
}

double emp_slider_range_value(const emp_slider_range_t *range, double index)
{
    if (range->scale > 0.0) {
        return (range->scaled_min + index * range->scaled_step) / range->scale;
    }
    /* fma rounds one time, and its product cannot overflow. */
    return index < range->count ? fma(index, range->step, range->min) : range->last;
}

double emp_slider_range_index(const emp_slider_range_t *range, double value)
{
    const double index = round(value / range->step - range->min / range->step);
    return fmax(0.0, fmin(index, range->count));
}
