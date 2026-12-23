#include <emp_internal/platform.h>
#include <empennage/post.h>

void emp_platform_accept_messages(void)
{
}

emp_result_t emp_post(emp_message_fn_t fn, void *data)
{
    (void)fn;
    (void)data;
    return EMP_ERROR_NOT_SUPPORTED;
}
