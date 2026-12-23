/* A color is not a number of steps. */

#include <empennage/style.h>

extern const emp_style_t emp_test_style;

const emp_style_t emp_test_style = {.gap = EMP_BLUE_500}; /* expect an error */
