#include <emp_internal/vulkan_surface.h>

#include <stddef.h>

emp_result_t emp_vulkan_load(emp_vulkan_fn_t *get_instance_proc_addr)
{
    *get_instance_proc_addr = NULL;
    return EMP_ERROR_NOT_SUPPORTED;
}

const char *const *emp_vulkan_window_extensions(uint32_t *count)
{
    *count = 0;
    return NULL;
}

bool emp_vulkan_can_present(struct VkInstance_T *instance, struct VkPhysicalDevice_T *device, uint32_t queue_family)
{
    (void)instance;
    (void)device;
    (void)queue_family;
    return false;
}

emp_result_t emp_window_create_surface(emp_window_t *window, struct VkInstance_T *instance,
                                       struct VkSurfaceKHR_T **surface)
{
    (void)window;
    (void)instance;
    *surface = NULL;
    return EMP_ERROR_NOT_SUPPORTED;
}
