#include <empennage/testkit.h>

void emp_check_image(const char *name)
{
    (void)name;
    emp_check(false, "The testkit does not support golden images yet.");
}
