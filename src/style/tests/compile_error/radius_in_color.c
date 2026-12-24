/* A radius is not a color. */

#include <empennage/style.h>

extern const emp_style_t emp_test_style;

const emp_style_t emp_test_style = {.bg = EMP_RADIUS_LG}; /* expect an error */
