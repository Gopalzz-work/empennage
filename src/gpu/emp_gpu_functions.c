/* Finds the addresses of the Vulkan functions while the program runs. */

#include "gpu_private.h"

#include <emp_internal/log.h>
#include <emp_internal/vulkan_surface.h>

#include <string.h>

emp_gpu_functions_t emp_vk;

static PFN_vkGetInstanceProcAddr get_instance_function;

typedef struct function_entry {
    const char *name;
    size_t offset; /* the place in emp_vk */
} function_entry_t;

static const function_entry_t library_functions[] = {
    {"vkEnumerateInstanceVersion", offsetof(emp_gpu_functions_t, EnumerateInstanceVersion)},
    {"vkEnumerateInstanceLayerProperties", offsetof(emp_gpu_functions_t, EnumerateInstanceLayerProperties)},
    {"vkCreateInstance", offsetof(emp_gpu_functions_t, CreateInstance)},
};

static const function_entry_t instance_functions[] = {
    {"vkDestroyInstance", offsetof(emp_gpu_functions_t, DestroyInstance)},
    {"vkEnumeratePhysicalDevices", offsetof(emp_gpu_functions_t, EnumeratePhysicalDevices)},
    {"vkGetPhysicalDeviceProperties", offsetof(emp_gpu_functions_t, GetPhysicalDeviceProperties)},
    {"vkGetPhysicalDeviceProperties2", offsetof(emp_gpu_functions_t, GetPhysicalDeviceProperties2)},
    {"vkGetPhysicalDeviceFeatures", offsetof(emp_gpu_functions_t, GetPhysicalDeviceFeatures)},
    {"vkGetPhysicalDeviceQueueFamilyProperties",
     offsetof(emp_gpu_functions_t, GetPhysicalDeviceQueueFamilyProperties)},
    {"vkGetPhysicalDeviceFormatProperties", offsetof(emp_gpu_functions_t, GetPhysicalDeviceFormatProperties)},
    {"vkEnumerateDeviceExtensionProperties", offsetof(emp_gpu_functions_t, EnumerateDeviceExtensionProperties)},
    {"vkGetPhysicalDeviceMemoryProperties", offsetof(emp_gpu_functions_t, GetPhysicalDeviceMemoryProperties)},
    {"vkCreateDevice", offsetof(emp_gpu_functions_t, CreateDevice)},
    {"vkGetDeviceProcAddr", offsetof(emp_gpu_functions_t, GetDeviceProcAddr)},
};

static const function_entry_t surface_functions[] = {
    {"vkDestroySurfaceKHR", offsetof(emp_gpu_functions_t, DestroySurfaceKHR)},
    {"vkGetPhysicalDeviceSurfaceSupportKHR", offsetof(emp_gpu_functions_t, GetPhysicalDeviceSurfaceSupportKHR)},
    {"vkGetPhysicalDeviceSurfaceCapabilitiesKHR",
     offsetof(emp_gpu_functions_t, GetPhysicalDeviceSurfaceCapabilitiesKHR)},
    {"vkGetPhysicalDeviceSurfaceFormatsKHR", offsetof(emp_gpu_functions_t, GetPhysicalDeviceSurfaceFormatsKHR)},
    {"vkGetPhysicalDeviceSurfacePresentModesKHR",
     offsetof(emp_gpu_functions_t, GetPhysicalDeviceSurfacePresentModesKHR)},
};

static const function_entry_t validation_functions[] = {
    {"vkCreateDebugUtilsMessengerEXT", offsetof(emp_gpu_functions_t, CreateDebugUtilsMessengerEXT)},
    {"vkDestroyDebugUtilsMessengerEXT", offsetof(emp_gpu_functions_t, DestroyDebugUtilsMessengerEXT)},
};

static const function_entry_t device_functions[] = {
    {"vkDestroyDevice", offsetof(emp_gpu_functions_t, DestroyDevice)},
    {"vkGetDeviceQueue", offsetof(emp_gpu_functions_t, GetDeviceQueue)},
    {"vkDeviceWaitIdle", offsetof(emp_gpu_functions_t, DeviceWaitIdle)},
    {"vkQueueSubmit2", offsetof(emp_gpu_functions_t, QueueSubmit2)},
    {"vkCreateSemaphore", offsetof(emp_gpu_functions_t, CreateSemaphore)},
    {"vkDestroySemaphore", offsetof(emp_gpu_functions_t, DestroySemaphore)},
    {"vkWaitSemaphores", offsetof(emp_gpu_functions_t, WaitSemaphores)},
    {"vkGetSemaphoreCounterValue", offsetof(emp_gpu_functions_t, GetSemaphoreCounterValue)},
    {"vkCreateCommandPool", offsetof(emp_gpu_functions_t, CreateCommandPool)},
    {"vkDestroyCommandPool", offsetof(emp_gpu_functions_t, DestroyCommandPool)},
    {"vkResetCommandPool", offsetof(emp_gpu_functions_t, ResetCommandPool)},
    {"vkAllocateCommandBuffers", offsetof(emp_gpu_functions_t, AllocateCommandBuffers)},
    {"vkBeginCommandBuffer", offsetof(emp_gpu_functions_t, BeginCommandBuffer)},
    {"vkEndCommandBuffer", offsetof(emp_gpu_functions_t, EndCommandBuffer)},
    {"vkAllocateMemory", offsetof(emp_gpu_functions_t, AllocateMemory)},
    {"vkFreeMemory", offsetof(emp_gpu_functions_t, FreeMemory)},
    {"vkMapMemory", offsetof(emp_gpu_functions_t, MapMemory)},
    {"vkInvalidateMappedMemoryRanges", offsetof(emp_gpu_functions_t, InvalidateMappedMemoryRanges)},
    {"vkCreateBuffer", offsetof(emp_gpu_functions_t, CreateBuffer)},
    {"vkDestroyBuffer", offsetof(emp_gpu_functions_t, DestroyBuffer)},
    {"vkGetBufferMemoryRequirements", offsetof(emp_gpu_functions_t, GetBufferMemoryRequirements)},
    {"vkBindBufferMemory", offsetof(emp_gpu_functions_t, BindBufferMemory)},
    {"vkCreateImage", offsetof(emp_gpu_functions_t, CreateImage)},
    {"vkDestroyImage", offsetof(emp_gpu_functions_t, DestroyImage)},
    {"vkGetImageMemoryRequirements", offsetof(emp_gpu_functions_t, GetImageMemoryRequirements)},
    {"vkBindImageMemory", offsetof(emp_gpu_functions_t, BindImageMemory)},
    {"vkCreateImageView", offsetof(emp_gpu_functions_t, CreateImageView)},
    {"vkDestroyImageView", offsetof(emp_gpu_functions_t, DestroyImageView)},
    {"vkCreateSampler", offsetof(emp_gpu_functions_t, CreateSampler)},
    {"vkDestroySampler", offsetof(emp_gpu_functions_t, DestroySampler)},
    {"vkCreateDescriptorSetLayout", offsetof(emp_gpu_functions_t, CreateDescriptorSetLayout)},
    {"vkDestroyDescriptorSetLayout", offsetof(emp_gpu_functions_t, DestroyDescriptorSetLayout)},
    {"vkCreateDescriptorPool", offsetof(emp_gpu_functions_t, CreateDescriptorPool)},
    {"vkDestroyDescriptorPool", offsetof(emp_gpu_functions_t, DestroyDescriptorPool)},
    {"vkAllocateDescriptorSets", offsetof(emp_gpu_functions_t, AllocateDescriptorSets)},
    {"vkFreeDescriptorSets", offsetof(emp_gpu_functions_t, FreeDescriptorSets)},
    {"vkUpdateDescriptorSets", offsetof(emp_gpu_functions_t, UpdateDescriptorSets)},
    {"vkCreateShaderModule", offsetof(emp_gpu_functions_t, CreateShaderModule)},
    {"vkDestroyShaderModule", offsetof(emp_gpu_functions_t, DestroyShaderModule)},
    {"vkCreatePipelineLayout", offsetof(emp_gpu_functions_t, CreatePipelineLayout)},
    {"vkDestroyPipelineLayout", offsetof(emp_gpu_functions_t, DestroyPipelineLayout)},
    {"vkCreatePipelineCache", offsetof(emp_gpu_functions_t, CreatePipelineCache)},
    {"vkDestroyPipelineCache", offsetof(emp_gpu_functions_t, DestroyPipelineCache)},
    {"vkGetPipelineCacheData", offsetof(emp_gpu_functions_t, GetPipelineCacheData)},
    {"vkCreateGraphicsPipelines", offsetof(emp_gpu_functions_t, CreateGraphicsPipelines)},
    {"vkDestroyPipeline", offsetof(emp_gpu_functions_t, DestroyPipeline)},
    {"vkCmdPipelineBarrier2", offsetof(emp_gpu_functions_t, CmdPipelineBarrier2)},
    {"vkCmdClearColorImage", offsetof(emp_gpu_functions_t, CmdClearColorImage)},
    {"vkCmdCopyImageToBuffer", offsetof(emp_gpu_functions_t, CmdCopyImageToBuffer)},
    {"vkCmdCopyBufferToImage", offsetof(emp_gpu_functions_t, CmdCopyBufferToImage)},
    {"vkCmdCopyImage", offsetof(emp_gpu_functions_t, CmdCopyImage)},
    {"vkCmdBlitImage", offsetof(emp_gpu_functions_t, CmdBlitImage)},
    {"vkCmdBeginRendering", offsetof(emp_gpu_functions_t, CmdBeginRendering)},
    {"vkCmdEndRendering", offsetof(emp_gpu_functions_t, CmdEndRendering)},
    {"vkCmdSetViewport", offsetof(emp_gpu_functions_t, CmdSetViewport)},
    {"vkCmdSetScissor", offsetof(emp_gpu_functions_t, CmdSetScissor)},
    {"vkCmdBindPipeline", offsetof(emp_gpu_functions_t, CmdBindPipeline)},
    {"vkCmdBindDescriptorSets", offsetof(emp_gpu_functions_t, CmdBindDescriptorSets)},
    {"vkCmdBindVertexBuffers", offsetof(emp_gpu_functions_t, CmdBindVertexBuffers)},
    {"vkCmdPushConstants", offsetof(emp_gpu_functions_t, CmdPushConstants)},
};

static const function_entry_t swapchain_functions[] = {
    {"vkCreateSwapchainKHR", offsetof(emp_gpu_functions_t, CreateSwapchainKHR)},
    {"vkDestroySwapchainKHR", offsetof(emp_gpu_functions_t, DestroySwapchainKHR)},
    {"vkGetSwapchainImagesKHR", offsetof(emp_gpu_functions_t, GetSwapchainImagesKHR)},
    {"vkAcquireNextImageKHR", offsetof(emp_gpu_functions_t, AcquireNextImageKHR)},
    {"vkQueuePresentKHR", offsetof(emp_gpu_functions_t, QueuePresentKHR)},
    {"vkCreateFence", offsetof(emp_gpu_functions_t, CreateFence)},
    {"vkDestroyFence", offsetof(emp_gpu_functions_t, DestroyFence)},
    {"vkWaitForFences", offsetof(emp_gpu_functions_t, WaitForFences)},
    {"vkResetFences", offsetof(emp_gpu_functions_t, ResetFences)},
};

enum {
    LIBRARY_FUNCTION_COUNT = sizeof(library_functions) / sizeof(library_functions[0]),
    INSTANCE_FUNCTION_COUNT = sizeof(instance_functions) / sizeof(instance_functions[0]),
    SURFACE_FUNCTION_COUNT = sizeof(surface_functions) / sizeof(surface_functions[0]),
    VALIDATION_FUNCTION_COUNT = sizeof(validation_functions) / sizeof(validation_functions[0]),
    DEVICE_FUNCTION_COUNT = sizeof(device_functions) / sizeof(device_functions[0]),
    SWAPCHAIN_FUNCTION_COUNT = sizeof(swapchain_functions) / sizeof(swapchain_functions[0])
};

/* Finds functions of the device, or of the instance if device is NULL, or of the library if both are NULL. */
static emp_result_t load(const function_entry_t *entries, size_t count, VkInstance instance, VkDevice device)
{
    for (size_t i = 0; i < count; i++) {
        const PFN_vkVoidFunction function = device != NULL ? emp_vk.GetDeviceProcAddr(device, entries[i].name)
                                                           : get_instance_function(instance, entries[i].name);
        if (function == NULL) {
            emp_log(emp_log_failure_level(), "The Vulkan library has no function %s. Empennage needs Vulkan 1.3.",
                    entries[i].name);
            return EMP_ERROR_NO_VULKAN;
        }
        /* The members have different function types, but all function pointers have the same size. */
        (void)memcpy((unsigned char *)&emp_vk + entries[i].offset, &function, sizeof(function));
    }
    return EMP_OK;
}

emp_result_t emp_gpu_load_library(void)
{
    emp_vk = (emp_gpu_functions_t){0};
    emp_vulkan_fn_t function = NULL;
    const emp_result_t result = emp_vulkan_load(&function);
    if (result != EMP_OK) {
        return result;
    }
    get_instance_function = (PFN_vkGetInstanceProcAddr)function;
    return load(library_functions, LIBRARY_FUNCTION_COUNT, NULL, NULL);
}

emp_result_t emp_gpu_load_instance(VkInstance instance, bool validation, bool windows)
{
    emp_result_t result = load(instance_functions, INSTANCE_FUNCTION_COUNT, instance, NULL);
    if (result == EMP_OK && windows) {
        result = load(surface_functions, SURFACE_FUNCTION_COUNT, instance, NULL);
    }
    if (result == EMP_OK && validation) {
        result = load(validation_functions, VALIDATION_FUNCTION_COUNT, instance, NULL);
    }
    return result;
}

emp_result_t emp_gpu_load_device(VkDevice device, bool windows)
{
    const emp_result_t result = load(device_functions, DEVICE_FUNCTION_COUNT, NULL, device);
    if (result != EMP_OK || !windows) {
        return result;
    }
    return load(swapchain_functions, SWAPCHAIN_FUNCTION_COUNT, NULL, device);
}

/* --- Errors --- */

static bool is_lost;
static uint32_t error_count;

bool emp_gpu_is_lost(void)
{
    return is_lost;
}

void emp_gpu_set_lost(bool lost)
{
    is_lost = lost;
}

uint32_t emp_gpu_error_count(void)
{
    return error_count;
}

emp_result_t emp_gpu_check(VkResult result, const char *function)
{
    if (result >= VK_SUCCESS) { /* A positive value is not an error, for example VK_INCOMPLETE. */
        return EMP_OK;
    }
    error_count++;
    if (result != VK_ERROR_DEVICE_LOST || !is_lost) { /* The other functions of a lost device return the same error. */
        emp_log(emp_log_failure_level(), "The Vulkan function %s returned the error %d.", function, (int)result);
    }
    is_lost = is_lost || result == VK_ERROR_DEVICE_LOST;
    switch (result) {
    case VK_ERROR_OUT_OF_HOST_MEMORY:
    case VK_ERROR_OUT_OF_DEVICE_MEMORY:
        return EMP_ERROR_OUT_OF_MEMORY;
    case VK_ERROR_DEVICE_LOST:
        return EMP_ERROR_GPU_LOST;
    default:
        return EMP_ERROR_GPU;
    }
}
