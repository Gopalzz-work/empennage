int emp_example_other(int value);

static int helper(int value)
{
    return value * 2;
}

int emp_example_other(int value)
{
    return helper(value);
}
