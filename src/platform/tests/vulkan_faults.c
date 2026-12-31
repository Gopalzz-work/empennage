/* One Vulkan function returns an error, and the test selects the function by its name. An object is then not made. The
 * functions with their own replacement in vulkan_spy.c call vulkan_fault themselves. */

#include "vulkan_faults.h"

#include <stddef.h>
#include <string.h>

static struct {
    PFN_vkCreateSemaphore CreateSemaphore;
    PFN_vkCreateFence CreateFence;
    PFN_vkResetFences ResetFences;
    PFN_vkCreateCommandPool CreateCommandPool;
    PFN_vkAllocateMemory AllocateMemory;
    PFN_vkCreateBuffer CreateBuffer;
    PFN_vkDestroyBuffer DestroyBuffer;
    PFN_vkCreateImageView CreateImageView;
    PFN_vkCreateSampler CreateSampler;
    PFN_vkCreateDescriptorSetLayout CreateDescriptorSetLayout;
    PFN_vkCreateDescriptorPool CreateDescriptorPool;
    PFN_vkCreateShaderModule CreateShaderModule;
    PFN_vkCreatePipelineLayout CreatePipelineLayout;
    PFN_vkAllocateCommandBuffers AllocateCommandBuffers;
    PFN_vkResetCommandPool ResetCommandPool;
    PFN_vkBeginCommandBuffer BeginCommandBuffer;
    PFN_vkEndCommandBuffer EndCommandBuffer;
    PFN_vkMapMemory MapMemory;
    PFN_vkInvalidateMappedMemoryRanges InvalidateMappedMemoryRanges;
    PFN_vkBindBufferMemory BindBufferMemory;
    PFN_vkBindImageMemory BindImageMemory;
    PFN_vkAllocateDescriptorSets AllocateDescriptorSets;
    PFN_vkCreatePipelineCache CreatePipelineCache;
    PFN_vkGetPipelineCacheData GetPipelineCacheData;
    PFN_vkCreateGraphicsPipelines CreateGraphicsPipelines;
    PFN_vkGetSwapchainImagesKHR GetSwapchainImagesKHR;
    PFN_vkGetSemaphoreCounterValue GetSemaphoreCounterValue;
    PFN_vkWaitSemaphores WaitSemaphores;
    PFN_vkDeviceWaitIdle DeviceWaitIdle;
    PFN_vkEnumerateInstanceLayerProperties EnumerateInstanceLayerProperties;
    PFN_vkEnumerateDeviceExtensionProperties EnumerateDeviceExtensionProperties;
    PFN_vkCreateDebugUtilsMessengerEXT CreateDebugUtilsMessengerEXT;
    PFN_vkGetPhysicalDeviceSurfaceSupportKHR GetPhysicalDeviceSurfaceSupportKHR;
    PFN_vkCreateInstance CreateInstance;
    PFN_vkDestroyInstance DestroyInstance;
    PFN_vkEnumerateInstanceVersion EnumerateInstanceVersion;
    PFN_vkEnumeratePhysicalDevices EnumeratePhysicalDevices;
    PFN_vkCreateDevice CreateDevice;
    PFN_vkDestroyDevice DestroyDevice;
    PFN_vkGetPhysicalDeviceProperties GetPhysicalDeviceProperties;
    PFN_vkGetPhysicalDeviceQueueFamilyProperties GetPhysicalDeviceQueueFamilyProperties;
    make_surface_fn_t MakeSurface;
} real;

bool vulkan_fault(const char *function, VkResult *result)
{
    vulkan_spy_t *spy = emp_test_vulkan_spy();
    if (spy->failing_function == NULL || strcmp(spy->failing_function, function) != 0 || spy->failure.count == 0U) {
        return false;
    }
    if (spy->failure_skip > 0U) {
        spy->failure_skip--;
        return false;
    }
    spy->failure.count -= spy->failure.count != UINT32_MAX ? 1U : 0U;
    *result = spy->failure.result;
    return true;
}

/* --- Objects of the device --- */

static VKAPI_ATTR VkResult VKAPI_CALL create_semaphore(VkDevice device, const VkSemaphoreCreateInfo *info,
                                                       const VkAllocationCallbacks *allocator, VkSemaphore *semaphore)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkCreateSemaphore", &result) ? result
                                                      : real.CreateSemaphore(device, info, allocator, semaphore);
}

static VKAPI_ATTR VkResult VKAPI_CALL create_fence(VkDevice device, const VkFenceCreateInfo *info,
                                                   const VkAllocationCallbacks *allocator, VkFence *fence)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkCreateFence", &result) ? result : real.CreateFence(device, info, allocator, fence);
}

static VKAPI_ATTR VkResult VKAPI_CALL reset_fences(VkDevice device, uint32_t count, const VkFence *fences)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkResetFences", &result) ? result : real.ResetFences(device, count, fences);
}

static VKAPI_ATTR VkResult VKAPI_CALL create_command_pool(VkDevice device, const VkCommandPoolCreateInfo *info,
                                                          const VkAllocationCallbacks *allocator, VkCommandPool *pool)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkCreateCommandPool", &result) ? result
                                                        : real.CreateCommandPool(device, info, allocator, pool);
}

static VKAPI_ATTR VkResult VKAPI_CALL allocate_memory(VkDevice device, const VkMemoryAllocateInfo *info,
                                                      const VkAllocationCallbacks *allocator, VkDeviceMemory *memory)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkAllocateMemory", &result) ? result : real.AllocateMemory(device, info, allocator, memory);
}

static VKAPI_ATTR VkResult VKAPI_CALL create_buffer(VkDevice device, const VkBufferCreateInfo *info,
                                                    const VkAllocationCallbacks *allocator, VkBuffer *buffer)
{
    VkResult result = VK_SUCCESS;
    if (vulkan_fault("vkCreateBuffer", &result)) {
        return result;
    }
    result = real.CreateBuffer(device, info, allocator, buffer);
    if (result == VK_SUCCESS) {
        emp_test_vulkan_spy()->buffers++;
        emp_test_vulkan_spy()->open_buffers++;
    }
    return result;
}

static VKAPI_ATTR void VKAPI_CALL destroy_buffer(VkDevice device, VkBuffer buffer, const VkAllocationCallbacks *allocator)
{
    emp_test_vulkan_spy()->open_buffers -= buffer != VK_NULL_HANDLE ? 1U : 0U;
    real.DestroyBuffer(device, buffer, allocator);
}

static VKAPI_ATTR VkResult VKAPI_CALL create_image_view(VkDevice device, const VkImageViewCreateInfo *info,
                                                        const VkAllocationCallbacks *allocator, VkImageView *view)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkCreateImageView", &result) ? result : real.CreateImageView(device, info, allocator, view);
}

static VKAPI_ATTR VkResult VKAPI_CALL create_sampler(VkDevice device, const VkSamplerCreateInfo *info,
                                                     const VkAllocationCallbacks *allocator, VkSampler *sampler)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkCreateSampler", &result) ? result : real.CreateSampler(device, info, allocator, sampler);
}

static VKAPI_ATTR VkResult VKAPI_CALL create_set_layout(VkDevice device, const VkDescriptorSetLayoutCreateInfo *info,
                                                        const VkAllocationCallbacks *allocator,
                                                        VkDescriptorSetLayout *layout)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkCreateDescriptorSetLayout", &result)
               ? result
               : real.CreateDescriptorSetLayout(device, info, allocator, layout);
}

static VKAPI_ATTR VkResult VKAPI_CALL create_descriptor_pool(VkDevice device, const VkDescriptorPoolCreateInfo *info,
                                                             const VkAllocationCallbacks *allocator,
                                                             VkDescriptorPool *pool)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkCreateDescriptorPool", &result) ? result
                                                           : real.CreateDescriptorPool(device, info, allocator, pool);
}

static VKAPI_ATTR VkResult VKAPI_CALL create_shader(VkDevice device, const VkShaderModuleCreateInfo *info,
                                                    const VkAllocationCallbacks *allocator, VkShaderModule *shader)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkCreateShaderModule", &result) ? result
                                                         : real.CreateShaderModule(device, info, allocator, shader);
}

static VKAPI_ATTR VkResult VKAPI_CALL create_pipeline_layout(VkDevice device, const VkPipelineLayoutCreateInfo *info,
                                                             const VkAllocationCallbacks *allocator,
                                                             VkPipelineLayout *layout)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkCreatePipelineLayout", &result) ? result
                                                           : real.CreatePipelineLayout(device, info, allocator, layout);
}

static VKAPI_ATTR VkResult VKAPI_CALL allocate_commands(VkDevice device, const VkCommandBufferAllocateInfo *info,
                                                        VkCommandBuffer *commands)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkAllocateCommandBuffers", &result) ? result
                                                             : real.AllocateCommandBuffers(device, info, commands);
}

static VKAPI_ATTR VkResult VKAPI_CALL reset_command_pool(VkDevice device, VkCommandPool pool,
                                                         VkCommandPoolResetFlags flags)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkResetCommandPool", &result) ? result : real.ResetCommandPool(device, pool, flags);
}

static VKAPI_ATTR VkResult VKAPI_CALL begin_commands(VkCommandBuffer commands, const VkCommandBufferBeginInfo *info)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkBeginCommandBuffer", &result) ? result : real.BeginCommandBuffer(commands, info);
}

static VKAPI_ATTR VkResult VKAPI_CALL end_commands(VkCommandBuffer commands)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkEndCommandBuffer", &result) ? result : real.EndCommandBuffer(commands);
}

static VKAPI_ATTR VkResult VKAPI_CALL map_memory(VkDevice device, VkDeviceMemory memory, VkDeviceSize offset,
                                                 VkDeviceSize size, VkMemoryMapFlags flags, void **data)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkMapMemory", &result) ? result : real.MapMemory(device, memory, offset, size, flags, data);
}

static VKAPI_ATTR VkResult VKAPI_CALL invalidate_memory(VkDevice device, uint32_t count,
                                                        const VkMappedMemoryRange *ranges)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkInvalidateMappedMemoryRanges", &result)
               ? result
               : real.InvalidateMappedMemoryRanges(device, count, ranges);
}

static VKAPI_ATTR VkResult VKAPI_CALL bind_buffer_memory(VkDevice device, VkBuffer buffer, VkDeviceMemory memory,
                                                         VkDeviceSize offset)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkBindBufferMemory", &result) ? result : real.BindBufferMemory(device, buffer, memory, offset);
}

static VKAPI_ATTR VkResult VKAPI_CALL bind_image_memory(VkDevice device, VkImage image, VkDeviceMemory memory,
                                                        VkDeviceSize offset)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkBindImageMemory", &result) ? result : real.BindImageMemory(device, image, memory, offset);
}

static VKAPI_ATTR VkResult VKAPI_CALL allocate_sets(VkDevice device, const VkDescriptorSetAllocateInfo *info,
                                                    VkDescriptorSet *sets)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkAllocateDescriptorSets", &result) ? result : real.AllocateDescriptorSets(device, info, sets);
}

static VKAPI_ATTR VkResult VKAPI_CALL create_pipeline_cache(VkDevice device, const VkPipelineCacheCreateInfo *info,
                                                            const VkAllocationCallbacks *allocator, VkPipelineCache *cache)
{
    VkResult result = VK_SUCCESS;
    emp_test_vulkan_spy()->pipeline_caches++;
    emp_test_vulkan_spy()->pipeline_cache_size = info->initialDataSize;
    return vulkan_fault("vkCreatePipelineCache", &result) ? result
                                                          : real.CreatePipelineCache(device, info, allocator, cache);
}

static VKAPI_ATTR VkResult VKAPI_CALL get_pipeline_cache_data(VkDevice device, VkPipelineCache cache, size_t *size,
                                                              void *data)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkGetPipelineCacheData", &result) ? result
                                                           : real.GetPipelineCacheData(device, cache, size, data);
}

static VKAPI_ATTR VkResult VKAPI_CALL create_pipelines(VkDevice device, VkPipelineCache cache, uint32_t count,
                                                       const VkGraphicsPipelineCreateInfo *infos,
                                                       const VkAllocationCallbacks *allocator, VkPipeline *pipelines)
{
    VkResult result = VK_SUCCESS;
    if (vulkan_fault("vkCreateGraphicsPipelines", &result)) {
        return result;
    }
    result = real.CreateGraphicsPipelines(device, cache, count, infos, allocator, pipelines);
    emp_test_vulkan_spy()->pipelines += result == VK_SUCCESS ? count : 0U;
    emp_test_vulkan_spy()->cached_pipelines += result == VK_SUCCESS && cache != VK_NULL_HANDLE ? count : 0U;
    return result;
}

static VKAPI_ATTR VkResult VKAPI_CALL get_swapchain_images(VkDevice device, VkSwapchainKHR swapchain, uint32_t *count,
                                                           VkImage *images)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkGetSwapchainImagesKHR", &result)
               ? result
               : real.GetSwapchainImagesKHR(device, swapchain, count, images);
}

static VKAPI_ATTR VkResult VKAPI_CALL get_counter(VkDevice device, VkSemaphore semaphore, uint64_t *value)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkGetSemaphoreCounterValue", &result)
               ? result
               : real.GetSemaphoreCounterValue(device, semaphore, value);
}

/* --- Waits --- */

/* The GPU completes its work also if the function returns an error, because the app then destroys the objects. */

static VKAPI_ATTR VkResult VKAPI_CALL wait_semaphores(VkDevice device, const VkSemaphoreWaitInfo *info,
                                                      uint64_t timeout)
{
    VkResult result = real.WaitSemaphores(device, info, timeout);
    (void)vulkan_fault("vkWaitSemaphores", &result);
    return result;
}

static VKAPI_ATTR VkResult VKAPI_CALL wait_idle(VkDevice device)
{
    VkResult result = real.DeviceWaitIdle(device);
    (void)vulkan_fault("vkDeviceWaitIdle", &result);
    return result;
}

/* --- Instance and device --- */

/* The device of cpu_device_first. It has only the functions that the app needs to compare the devices. */
static int cpu_device;

static bool is_cpu_device(VkPhysicalDevice device)
{
    return (const void *)device == &cpu_device;
}

static VKAPI_ATTR VkResult VKAPI_CALL enumerate_layers(uint32_t *count, VkLayerProperties *layers)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkEnumerateInstanceLayerProperties", &result)
               ? result
               : real.EnumerateInstanceLayerProperties(count, layers);
}

static VKAPI_ATTR VkResult VKAPI_CALL enumerate_extensions(VkPhysicalDevice device, const char *layer, uint32_t *count,
                                                           VkExtensionProperties *extensions)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkEnumerateDeviceExtensionProperties", &result)
               ? result
               : real.EnumerateDeviceExtensionProperties(device, layer, count, extensions);
}

static VKAPI_ATTR VkResult VKAPI_CALL create_messenger(VkInstance instance,
                                                       const VkDebugUtilsMessengerCreateInfoEXT *info,
                                                       const VkAllocationCallbacks *allocator,
                                                       VkDebugUtilsMessengerEXT *messenger)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkCreateDebugUtilsMessengerEXT", &result)
               ? result
               : real.CreateDebugUtilsMessengerEXT(instance, info, allocator, messenger);
}

static VKAPI_ATTR VkResult VKAPI_CALL get_surface_support(VkPhysicalDevice device, uint32_t family,
                                                          VkSurfaceKHR surface, VkBool32 *supported)
{
    VkResult result = VK_SUCCESS;
    return vulkan_fault("vkGetPhysicalDeviceSurfaceSupportKHR", &result)
               ? result
               : real.GetPhysicalDeviceSurfaceSupportKHR(device, family, surface, supported);
}

static VKAPI_ATTR VkResult VKAPI_CALL get_version(uint32_t *version)
{
    VkResult result = real.EnumerateInstanceVersion(version);
    if (emp_test_vulkan_spy()->old_instance) {
        *version = VK_API_VERSION_1_2;
    }
    (void)vulkan_fault("vkEnumerateInstanceVersion", &result);
    return result;
}

static VKAPI_ATTR VkResult VKAPI_CALL create_instance(const VkInstanceCreateInfo *info,
                                                      const VkAllocationCallbacks *allocator, VkInstance *instance)
{
    VkResult result = VK_SUCCESS;
    if (vulkan_fault("vkCreateInstance", &result)) {
        return result;
    }
    result = real.CreateInstance(info, allocator, instance);
    emp_test_vulkan_spy()->instances += result == VK_SUCCESS ? 1U : 0U;
    emp_test_vulkan_spy()->open_instances += result == VK_SUCCESS ? 1U : 0U;
    return result;
}

static VKAPI_ATTR void VKAPI_CALL destroy_instance(VkInstance instance, const VkAllocationCallbacks *allocator)
{
    emp_test_vulkan_spy()->open_instances--;
    real.DestroyInstance(instance, allocator);
}

static VKAPI_ATTR VkResult VKAPI_CALL enumerate_devices(VkInstance instance, uint32_t *count, VkPhysicalDevice *devices)
{
    VkResult result = VK_SUCCESS;
    if (vulkan_fault("vkEnumeratePhysicalDevices", &result)) {
        return result;
    }
    const uint32_t size = *count;
    result = real.EnumeratePhysicalDevices(instance, count, devices);
    *count = emp_test_vulkan_spy()->no_devices ? 0U : *count;
    if (emp_test_vulkan_spy()->cpu_device_first && devices != NULL && *count < size) {
        (void)memmove(&devices[1], &devices[0], *count * sizeof(*devices));
        (void)memcpy(&devices[0], &(void *){&cpu_device}, sizeof(*devices));
        (*count)++;
    }
    return result;
}

static VKAPI_ATTR void VKAPI_CALL get_properties(VkPhysicalDevice device, VkPhysicalDeviceProperties *properties)
{
    if (is_cpu_device(device)) {
        *properties = (VkPhysicalDeviceProperties){
            .apiVersion = VK_API_VERSION_1_3, .deviceType = VK_PHYSICAL_DEVICE_TYPE_CPU, .deviceName = "CPU device"};
        return;
    }
    real.GetPhysicalDeviceProperties(device, properties);
    const VkPhysicalDeviceType *type = emp_test_vulkan_spy()->device_type;
    properties->deviceType = type != NULL ? *type : properties->deviceType;
    properties->driverVersion += emp_test_vulkan_spy()->other_driver ? 1U : 0U;
}

static VKAPI_ATTR void VKAPI_CALL get_queue_families(VkPhysicalDevice device, uint32_t *count,
                                                     VkQueueFamilyProperties *families)
{
    if (is_cpu_device(device)) {
        *count = 1;
        *families = (VkQueueFamilyProperties){.queueFlags = VK_QUEUE_GRAPHICS_BIT, .queueCount = 1};
        return;
    }
    real.GetPhysicalDeviceQueueFamilyProperties(device, count, families);
    for (uint32_t i = 0; families != NULL && i < *count && emp_test_vulkan_spy()->no_graphics; i++) {
        families[i].queueFlags &= ~(VkQueueFlags)VK_QUEUE_GRAPHICS_BIT;
    }
}

static VKAPI_ATTR VkResult VKAPI_CALL create_device(VkPhysicalDevice physical_device, const VkDeviceCreateInfo *info,
                                                    const VkAllocationCallbacks *allocator, VkDevice *device)
{
    VkResult result = VK_SUCCESS;
    if (vulkan_fault("vkCreateDevice", &result)) {
        return result;
    }
    result = real.CreateDevice(physical_device, info, allocator, device);
    emp_test_vulkan_spy()->open_devices += result == VK_SUCCESS ? 1U : 0U;
    emp_test_vulkan_spy()->devices += result == VK_SUCCESS ? 1U : 0U;
    return result;
}

static VKAPI_ATTR void VKAPI_CALL destroy_device(VkDevice device, const VkAllocationCallbacks *allocator)
{
    emp_test_vulkan_spy()->open_devices--;
    real.DestroyDevice(device, allocator);
}

/* The functions of the window systems have the same arguments, except for the type of the description. */
static VKAPI_ATTR VkResult VKAPI_CALL create_surface(VkInstance instance, const void *info,
                                                     const VkAllocationCallbacks *allocator, VkSurfaceKHR *surface)
{
    VkResult result = VK_SUCCESS;
    if (vulkan_fault("vkCreateSurface", &result)) {
        return result;
    }
    result = real.MakeSurface(instance, info, allocator, surface);
    emp_test_vulkan_spy()->surfaces += result == VK_SUCCESS ? 1U : 0U;
    return result;
}

/* --- Function addresses --- */

static const struct {
    const char *name;
    PFN_vkVoidFunction function;
    void *real; /* the place for the address of the real function */
} replacements[] = {
    {"vkCreateSemaphore", (PFN_vkVoidFunction)create_semaphore, &real.CreateSemaphore},
    {"vkCreateFence", (PFN_vkVoidFunction)create_fence, &real.CreateFence},
    {"vkResetFences", (PFN_vkVoidFunction)reset_fences, &real.ResetFences},
    {"vkCreateCommandPool", (PFN_vkVoidFunction)create_command_pool, &real.CreateCommandPool},
    {"vkAllocateMemory", (PFN_vkVoidFunction)allocate_memory, &real.AllocateMemory},
    {"vkCreateBuffer", (PFN_vkVoidFunction)create_buffer, &real.CreateBuffer},
    {"vkDestroyBuffer", (PFN_vkVoidFunction)destroy_buffer, &real.DestroyBuffer},
    {"vkCreateImageView", (PFN_vkVoidFunction)create_image_view, &real.CreateImageView},
    {"vkCreateSampler", (PFN_vkVoidFunction)create_sampler, &real.CreateSampler},
    {"vkCreateDescriptorSetLayout", (PFN_vkVoidFunction)create_set_layout, &real.CreateDescriptorSetLayout},
    {"vkCreateDescriptorPool", (PFN_vkVoidFunction)create_descriptor_pool, &real.CreateDescriptorPool},
    {"vkCreateShaderModule", (PFN_vkVoidFunction)create_shader, &real.CreateShaderModule},
    {"vkCreatePipelineLayout", (PFN_vkVoidFunction)create_pipeline_layout, &real.CreatePipelineLayout},
    {"vkAllocateCommandBuffers", (PFN_vkVoidFunction)allocate_commands, &real.AllocateCommandBuffers},
    {"vkResetCommandPool", (PFN_vkVoidFunction)reset_command_pool, &real.ResetCommandPool},
    {"vkBeginCommandBuffer", (PFN_vkVoidFunction)begin_commands, &real.BeginCommandBuffer},
    {"vkEndCommandBuffer", (PFN_vkVoidFunction)end_commands, &real.EndCommandBuffer},
    {"vkMapMemory", (PFN_vkVoidFunction)map_memory, &real.MapMemory},
    {"vkInvalidateMappedMemoryRanges", (PFN_vkVoidFunction)invalidate_memory, &real.InvalidateMappedMemoryRanges},
    {"vkBindBufferMemory", (PFN_vkVoidFunction)bind_buffer_memory, &real.BindBufferMemory},
    {"vkBindImageMemory", (PFN_vkVoidFunction)bind_image_memory, &real.BindImageMemory},
    {"vkAllocateDescriptorSets", (PFN_vkVoidFunction)allocate_sets, &real.AllocateDescriptorSets},
    {"vkCreatePipelineCache", (PFN_vkVoidFunction)create_pipeline_cache, &real.CreatePipelineCache},
    {"vkGetPipelineCacheData", (PFN_vkVoidFunction)get_pipeline_cache_data, &real.GetPipelineCacheData},
    {"vkCreateGraphicsPipelines", (PFN_vkVoidFunction)create_pipelines, &real.CreateGraphicsPipelines},
    {"vkGetSwapchainImagesKHR", (PFN_vkVoidFunction)get_swapchain_images, &real.GetSwapchainImagesKHR},
    {"vkGetSemaphoreCounterValue", (PFN_vkVoidFunction)get_counter, &real.GetSemaphoreCounterValue},
    {"vkWaitSemaphores", (PFN_vkVoidFunction)wait_semaphores, &real.WaitSemaphores},
    {"vkDeviceWaitIdle", (PFN_vkVoidFunction)wait_idle, &real.DeviceWaitIdle},
    {"vkEnumerateInstanceLayerProperties", (PFN_vkVoidFunction)enumerate_layers,
     &real.EnumerateInstanceLayerProperties},
    {"vkEnumerateDeviceExtensionProperties", (PFN_vkVoidFunction)enumerate_extensions,
     &real.EnumerateDeviceExtensionProperties},
    {"vkCreateDebugUtilsMessengerEXT", (PFN_vkVoidFunction)create_messenger, &real.CreateDebugUtilsMessengerEXT},
    {"vkGetPhysicalDeviceSurfaceSupportKHR", (PFN_vkVoidFunction)get_surface_support,
     &real.GetPhysicalDeviceSurfaceSupportKHR},
    {"vkEnumerateInstanceVersion", (PFN_vkVoidFunction)get_version, &real.EnumerateInstanceVersion},
    {"vkCreateInstance", (PFN_vkVoidFunction)create_instance, &real.CreateInstance},
    {"vkDestroyInstance", (PFN_vkVoidFunction)destroy_instance, &real.DestroyInstance},
    {"vkEnumeratePhysicalDevices", (PFN_vkVoidFunction)enumerate_devices, &real.EnumeratePhysicalDevices},
    {"vkGetPhysicalDeviceProperties", (PFN_vkVoidFunction)get_properties, &real.GetPhysicalDeviceProperties},
    {"vkGetPhysicalDeviceQueueFamilyProperties", (PFN_vkVoidFunction)get_queue_families,
     &real.GetPhysicalDeviceQueueFamilyProperties},
    {"vkCreateDevice", (PFN_vkVoidFunction)create_device, &real.CreateDevice},
    {"vkDestroyDevice", (PFN_vkVoidFunction)destroy_device, &real.DestroyDevice},
    {"vkCreateWin32SurfaceKHR", (PFN_vkVoidFunction)create_surface, &real.MakeSurface},
    {"vkCreateXlibSurfaceKHR", (PFN_vkVoidFunction)create_surface, &real.MakeSurface},
    {"vkCreateXcbSurfaceKHR", (PFN_vkVoidFunction)create_surface, &real.MakeSurface},
};

PFN_vkVoidFunction vulkan_fault_replace(const char *name, PFN_vkVoidFunction function)
{
    for (size_t i = 0; i < sizeof(replacements) / sizeof(replacements[0]) && function != NULL; i++) {
        if (strcmp(replacements[i].name, name) == 0) {
            (void)memcpy(replacements[i].real, &function, sizeof(function));
            return replacements[i].function;
        }
    }
    return function;
}
