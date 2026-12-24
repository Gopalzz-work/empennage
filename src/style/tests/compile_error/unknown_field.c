/* The style has no field with this name. */

#include <empennage/style.h>

extern const emp_style_t emp_test_style;

const emp_style_t emp_test_style = {.gapp = 4}; /* expect an error */
