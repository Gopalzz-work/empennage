/* A direction is not an alignment. */

#include <empennage/style.h>

extern const emp_style_t emp_test_style;

const emp_style_t emp_test_style = {.items = EMP_ROW}; /* expect an error */
