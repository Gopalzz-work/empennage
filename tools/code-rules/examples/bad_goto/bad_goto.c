/* Rule 1: no goto. One goto is in code that no system compiles. */

int emp_example_goto(int count);

int emp_example_goto(int count)
{
    int sum = 0;
#if 0
    goto done;
#endif
    for (int i = 0; i < count; i++) {
        sum += i;
        if (sum > 100) {
            /*
             * The checks must count
             * the lines of a comment.
             */

            goto done;
        }
    }
done:
    return sum;
}
