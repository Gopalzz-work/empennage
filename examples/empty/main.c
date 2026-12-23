/* The smallest Empennage app. It starts and stops, and it shows nothing. */

#include <empennage/empennage.h>

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    emp_result_t result = emp_start(NULL);
    if (result != EMP_OK) {
        (void)fprintf(stderr, "Empennage did not start: error %d\n", (int)result);
        return EXIT_FAILURE;
    }

    result = emp_stop();
    if (result != EMP_OK) {
        (void)fprintf(stderr, "Empennage did not stop: error %d\n", (int)result);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
