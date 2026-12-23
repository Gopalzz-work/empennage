/* Rule 10: no static analysis warnings. */

#include <stddef.h>

int emp_example_null(int value);

int emp_example_null(int value)
{
    const int *source = NULL;
    if (value > 0) {
        source = &value;
    }
    return *source;
}
