/* A color is not a layout. */

#include <empennage/style.h>

extern const emp_style_t emp_test_style;

const emp_style_t emp_test_style = {.flow = EMP_BLUE_500}; /* expect an error */
