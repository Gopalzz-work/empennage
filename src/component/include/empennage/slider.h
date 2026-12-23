/* The slider component.
 *
 * - The values are min, min + step, min + 2 * step and so on. The last value is max, or the last step below max. Each value
 *   has only one rounding: a step of 0.1 gives exactly the numbers 0.1, 0.2 and 0.3.
 * - Mouse and touch: a press moves the knob to its position, and a drag moves it more. A parent that scrolls does not move.
 * - Keys: Right and Up add one step, Left and Down subtract one step. Page Up and Page Down move by a tenth of the steps,
 *   Home and End go to the first and to the last value. A held key repeats.
 * - The width is 160 logical pixels. To change it, set w in the style.
 * - To change the colors, use emp_style_apply_part with LV_PART_ITEMS (the track), LV_PART_INDICATOR (the filled part of the
 *   track) or LV_PART_KNOB. */

#ifndef EMPENNAGE_SLIDER_H
#define EMPENNAGE_SLIDER_H

#include <empennage/component.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A callback receives the new value. It can delete the slider, its parent or its window. If on_change deletes the slider,
 * on_commit does not run. A window closes after the callbacks, thus on_commit can still run after emp_window_close. */
typedef void (*emp_slider_fn_t)(lv_obj_t *slider, double value, void *user_data);

typedef struct emp_slider_desc {
    double min;
    double max;   /* If min and max are 0, the range is 0 to 100. */
    double step;  /* 0: 1. The largest of min and max can have 1e14 steps or fewer, because a double is not exact enough for
                   * more. */
    double value; /* The component uses the nearest step. If 0 is outside the range, 0 selects min. A different value
                   * outside the range is an error. */
    emp_size_t size;
    bool disabled;

    emp_slider_fn_t on_change; /* each change of the value */
    emp_slider_fn_t on_commit; /* the end of a drag that changed the value, and each change with a key */

    const emp_style_t *style;
    const char *accessible_name; /* A slider has no text. If this is NULL, the log has a warning. */
    void *user_data;
} emp_slider_desc_t;

/* Makes a slider. emp_last_error returns EMP_ERROR_INVALID_ARGUMENT if max is not above min, if step is negative, larger than the
 * range or too small for it, or if a number is not finite. */
lv_obj_t *emp_slider_create(lv_obj_t *parent, const emp_slider_desc_t *desc);

/* Returns EMP_ERROR_INVALID_ARGUMENT if the value is outside the range. */
emp_result_t emp_slider_set_value(lv_obj_t *slider, double value);

/* Returns the value. */
double emp_slider_value(const lv_obj_t *slider);

#ifdef __cplusplus
}
#endif

#endif
