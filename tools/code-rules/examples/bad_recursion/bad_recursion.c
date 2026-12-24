/* Rule 1: no recursion, in one function or through two source files. */

#include "recursion.h"

static int count_down(int value)
{
    return value <= 0 ? 0 : count_down(value - 1);
}

int emp_example_count(int value)
{
    return count_down(value);
}

int emp_example_even(unsigned int value)
{
    return value == 0U ? 1 : emp_example_odd(value - 1U);
}
