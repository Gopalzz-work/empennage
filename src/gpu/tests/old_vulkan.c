/* A Vulkan library with one device that supports only Vulkan 1.2. It has only the functions that a program needs before
 * it selects a device. A test cannot get such a device in a different way, because each driver of a current computer
 * supports Vulkan 1.3. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan_core.h>

static int instance_data;
static int device_data;

static VKAPI_ATTR VkResult VKAPI_CALL enumerate_version(uint32_t *version)
{
    *version = VK_API_VERSION_1_3; /* The version of the library, not of the device */
    return VK_SUCCESS;
}

static VKAPI_ATTR VkResult VKAPI_CALL enumerate_layers(uint32_t *count, VkLayerProperties *layers)
{
    if (layers != NULL && *count > 0U) {
        layers[0] = (VkLayerProperties){.layerName = "VK_LAYER_KHRONOS_validation", .specVersion = VK_API_VERSION_1_3};
    }
    *count = 1;
    return VK_SUCCESS;
}

static VKAPI_ATTR VkResult VKAPI_CALL create_instance(const VkInstanceCreateInfo *info,
                                                      const VkAllocationCallbacks *allocator, VkInstance *instance)
{
    (void)info;
    (void)allocator;
    *instance = (VkInstance)(void *)&instance_data;
    return VK_SUCCESS;
}

static VKAPI_ATTR void VKAPI_CALL destroy_instance(VkInstance instance, const VkAllocationCallbacks *allocator)
{
    (void)instance;
    (void)allocator;
}

static VKAPI_ATTR VkResult VKAPI_CALL create_messenger(VkInstance instance,
                                                       const VkDebugUtilsMessengerCreateInfoEXT *info,
                                                       const VkAllocationCallbacks *allocator,
                                                       VkDebugUtilsMessengerEXT *messenger)
{
    (void)instance;
    (void)info;
    (void)allocator;
    *messenger = VK_NULL_HANDLE;
    return VK_SUCCESS;
}

static VKAPI_ATTR void VKAPI_CALL destroy_messenger(VkInstance instance, VkDebugUtilsMessengerEXT messenger,
                                                    const VkAllocationCallbacks *allocator)
{
    (void)instance;
    (void)messenger;
    (void)allocator;
}

static VKAPI_ATTR VkResult VKAPI_CALL enumerate_devices(VkInstance instance, uint32_t *count, VkPhysicalDevice *devices)
{
    (void)instance;
    if (devices != NULL && *count > 0U) {
        devices[0] = (VkPhysicalDevice)(void *)&device_data;
    }
    *count = 1;
    return VK_SUCCESS;
}

static VKAPI_ATTR void VKAPI_CALL get_properties(VkPhysicalDevice device, VkPhysicalDeviceProperties *properties)
{
    (void)device;
    *properties = (VkPhysicalDeviceProperties){
        .apiVersion = VK_MAKE_API_VERSION(0, 1, 2, 131),
        .deviceType = VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU,
        .deviceName = "Old GPU",
    };
}

/* All other functions of Vulkan. A program that calls one of them did not examine the version of the device. */
static VKAPI_ATTR void VKAPI_CALL unexpected_call(void)
{
    (void)fputs("The program uses a device without Vulkan 1.3.\n", stderr);
    abort();
}

static const struct {
    const char *name;
    PFN_vkVoidFunction function;
} functions[] = {
    {"vkEnumerateInstanceVersion", (PFN_vkVoidFunction)enumerate_version},
    {"vkEnumerateInstanceLayerProperties", (PFN_vkVoidFunction)enumerate_layers},
    {"vkCreateInstance", (PFN_vkVoidFunction)create_instance},
    {"vkDestroyInstance", (PFN_vkVoidFunction)destroy_instance},
    {"vkCreateDebugUtilsMessengerEXT", (PFN_vkVoidFunction)create_messenger},
    {"vkDestroyDebugUtilsMessengerEXT", (PFN_vkVoidFunction)destroy_messenger},
    {"vkEnumeratePhysicalDevices", (PFN_vkVoidFunction)enumerate_devices},
    {"vkGetPhysicalDeviceProperties", (PFN_vkVoidFunction)get_properties},
};

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance instance, const char *name)
{
    (void)instance;
    for (size_t i = 0; i < sizeof(functions) / sizeof(functions[0]); i++) {
        if (strcmp(functions[i].name, name) == 0) {
            return functions[i].function;
        }
    }
    return unexpected_call;
}
