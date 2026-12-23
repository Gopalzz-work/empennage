/* The slider component. */

#ifndef EMPENNAGE_SLIDER_H
#define EMPENNAGE_SLIDER_H

#include <empennage/component.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A callback receives the new value. */
typedef void (*emp_slider_fn_t)(lv_obj_t *slider, double value, void *user_data);

typedef struct emp_slider_desc {
    double min;
    double max;   /* If min and max are 0, the range is 0 to 100. */
    double step;  /* 0: 1 */
    double value; /* The component uses the nearest step. If 0 is outside the range, 0 selects min. A different value
                   * outside the range is an error. */
    emp_size_t size;
    bool disabled;

    emp_slider_fn_t on_change; /* each change of the value */
    emp_slider_fn_t on_commit; /* the end of a drag, and each change with a key */

    const emp_style_t *style;
    const char *accessible_name; /* A slider has no text. If this is NULL, the log has a warning. */
    void *user_data;
} emp_slider_desc_t;

/* Makes a slider. emp_last_error returns EMP_ERROR_INVALID_ARGUMENT if max is not above min, or if step is negative or larger than the
 * range. */
lv_obj_t *emp_slider_create(lv_obj_t *parent, const emp_slider_desc_t *desc);

/* Returns EMP_ERROR_INVALID_ARGUMENT if the value is outside the range. */
emp_result_t emp_slider_set_value(lv_obj_t *slider, double value);

/* Returns the value. */
double emp_slider_value(const lv_obj_t *slider);

#ifdef __cplusplus
}
#endif

#endif
