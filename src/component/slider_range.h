/* The numbers of a slider: a range with steps. Step 0 is min. */

#ifndef EMP_SLIDER_RANGE_H
#define EMP_SLIDER_RANGE_H

/* The index of a step is a whole number in a double, because a range can have more steps than an int32_t can count. */
typedef struct emp_slider_range {
    double min;
    double max;
    double step;
    double count; /* the index of the last step. It is 1 or more. */
    double last;  /* the value of the last step */

    /* If min and step are short decimal numbers, value = (scaled_min + index * scaled_step) / scale, and these three are
     * whole numbers. If they are not, scale is 0. */
    double scale;
    double scaled_min;
    double scaled_step;
} emp_slider_range_t;

/* Calculates the range. Returns NULL, or the reason why the numbers are wrong. */
const char *emp_slider_range_start(emp_slider_range_t *range, double min, double max, double step);

/* Returns the value of a step. It has no sum of errors: 0.1 steps give the same numbers as the literals 0.1, 0.2 and
 * 0.3 in C. index is a whole number from 0 to count. */
double emp_slider_range_value(const emp_slider_range_t *range, double index);

/* Returns the index of the step that is nearest to a value of the range. */
double emp_slider_range_index(const emp_slider_range_t *range, double value);

#endif
