#include <emp_internal/gpu.h>

emp_result_t emp_gpu_start(const emp_config_t *config)
{
    (void)config;
    return EMP_ERROR_NOT_SUPPORTED;
}

void emp_gpu_stop(void)
{
}

emp_result_t emp_gpu_restart(void)
{
    return EMP_ERROR_NOT_SUPPORTED;
}

const emp_gpu_device_t *emp_gpu_device(void)
{
    return NULL;
}

PFN_vkVoidFunction emp_gpu_function(const char *name)
{
    (void)name;
    return NULL;
}

void emp_gpu_get_info(emp_renderer_info_t *info)
{
    *info = (emp_renderer_info_t){.renderer = EMP_RENDERER_VULKAN};
}

void emp_gpu_simulate_reset(void)
{
}
