#include <emp_internal/gpu.h>

emp_result_t emp_gpu_target_create(emp_window_t *window, emp_gpu_target_t **target)
{
    (void)window;
    *target = NULL;
    return EMP_ERROR_NOT_SUPPORTED;
}

void emp_gpu_target_destroy(emp_gpu_target_t *target)
{
    (void)target;
}

emp_result_t emp_gpu_frame_begin(emp_gpu_target_t *target, uint32_t width, uint32_t height, emp_gpu_frame_t *frame)
{
    (void)width;
    (void)height;
    *frame = (emp_gpu_frame_t){.target = target};
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_gpu_pass_begin(emp_gpu_frame_t *frame, emp_gpu_texture_t *texture, VkRect2D area, bool clear)
{
    (void)frame;
    (void)texture;
    (void)area;
    (void)clear;
    return EMP_ERROR_NOT_SUPPORTED;
}

void emp_gpu_bind(emp_gpu_frame_t *frame, const emp_gpu_pipeline_t *pipeline, const emp_gpu_texture_t *texture)
{
    (void)frame;
    (void)pipeline;
    (void)texture;
}

void emp_gpu_push(emp_gpu_frame_t *frame, const void *data, size_t size)
{
    (void)frame;
    (void)data;
    (void)size;
}

emp_result_t emp_gpu_instances(emp_gpu_frame_t *frame, size_t size, void **data)
{
    (void)frame;
    (void)size;
    *data = NULL;
    return EMP_ERROR_NOT_SUPPORTED;
}

void emp_gpu_pass_end(emp_gpu_frame_t *frame)
{
    (void)frame;
}

emp_result_t emp_gpu_copy(emp_gpu_frame_t *frame, const emp_gpu_texture_t *source, VkRect2D area,
                          emp_gpu_texture_t *destination)
{
    (void)frame;
    (void)source;
    (void)area;
    (void)destination;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_gpu_frame_end(emp_gpu_frame_t *frame, const VkRect2D *changed, uint32_t changed_count)
{
    (void)frame;
    (void)changed;
    (void)changed_count;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_gpu_target_read(emp_gpu_target_t *target, uint8_t *pixels, size_t size)
{
    (void)target;
    (void)pixels;
    (void)size;
    return EMP_ERROR_NOT_SUPPORTED;
}
