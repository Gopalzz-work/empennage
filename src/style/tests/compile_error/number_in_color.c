/* A number is not a color. */

#include <empennage/style.h>

extern const emp_style_t emp_test_style;

const emp_style_t emp_test_style = {.bg = 4}; /* expect an error */
