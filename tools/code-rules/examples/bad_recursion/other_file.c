#include "recursion.h"

int emp_example_odd(unsigned int value)
{
    return value == 0U ? 0 : emp_example_even(value - 1U);
}
