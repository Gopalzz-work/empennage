#include <emp_internal/gpu.h>

emp_result_t emp_gpu_texture_create(const emp_gpu_texture_desc_t *desc, emp_gpu_texture_t **texture)
{
    (void)desc;
    *texture = NULL;
    return EMP_ERROR_NOT_SUPPORTED;
}

void emp_gpu_texture_destroy(emp_gpu_texture_t *texture)
{
    (void)texture;
}

emp_result_t emp_gpu_texture_write(emp_gpu_texture_t *texture, VkRect2D area, const void *pixels, size_t stride)
{
    (void)texture;
    (void)area;
    (void)pixels;
    (void)stride;
    return EMP_ERROR_NOT_SUPPORTED;
}

uint32_t emp_gpu_allocation_count(void)
{
    return 0;
}

emp_result_t emp_gpu_texture_read(emp_gpu_texture_t *texture, void *pixels, size_t size)
{
    (void)texture;
    (void)pixels;
    (void)size;
    return EMP_ERROR_NOT_SUPPORTED;
}
