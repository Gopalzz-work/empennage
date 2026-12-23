#include <emp_internal/memory.h>
#include <empennage/testkit.h>

#include <stddef.h>

emp_result_t emp_test_start(const emp_test_desc_t *desc)
{
    (void)desc;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_test_stop(void)
{
    return EMP_ERROR_NOT_SUPPORTED;
}

lv_obj_t *emp_test_screen(void)
{
    return NULL;
}

emp_result_t emp_test_select_window(emp_window_t *window)
{
    (void)window;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_test_resize(int32_t width, int32_t height)
{
    (void)width;
    (void)height;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_test_set_scale(float scale)
{
    (void)scale;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_test_run(uint32_t milliseconds)
{
    (void)milliseconds;
    return EMP_ERROR_NOT_SUPPORTED;
}

uint32_t emp_test_frame_count(void)
{
    return 0;
}

uint64_t emp_test_allocation_count(void)
{
    return emp_allocation_count();
}

emp_result_t emp_test_reset_gpu(void)
{
    return EMP_ERROR_NOT_SUPPORTED;
}
