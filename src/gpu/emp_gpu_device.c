/* Starts Vulkan and selects the GPU. */

#include "gpu_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/render_driver.h>

#include <stdio.h>
#include <string.h>

enum {
    DEVICES_MAX = 16,
    QUEUE_FAMILIES_MAX = 32
};

static const char validation_layer[] = "VK_LAYER_KHRONOS_validation";

static emp_gpu_device_t gpu;
static emp_renderer_info_t gpu_info;
static VkDebugUtilsMessengerEXT messenger;
static bool hides_dual_source; /* A test called emp_gpu_simulate_no_dual_source. */

/* --- Instance --- */

static bool has_validation_layer(void)
{
    uint32_t count = 0;
    if (emp_gpu_check(emp_vk.EnumerateInstanceLayerProperties(&count, NULL), "vkEnumerateInstanceLayerProperties") !=
            EMP_OK ||
        count == 0U) {
        return false;
    }
    VkLayerProperties *layers = emp_alloc_zeroed(count, sizeof(*layers));
    if (layers == NULL) {
        return false;
    }
    bool found = false;
    /* The result VK_INCOMPLETE has no effect: the program got the layers that existed at the first call. */
    if (emp_gpu_check(emp_vk.EnumerateInstanceLayerProperties(&count, layers), "vkEnumerateInstanceLayerProperties") ==
        EMP_OK) {
        for (uint32_t i = 0; i < count && !found; i++) {
            found = strcmp(layers[i].layerName, validation_layer) == 0;
        }
    }
    emp_free(layers);
    return found;
}

static emp_result_t make_instance(bool validation)
{
    /* The layer examines the barriers between GPU commands only if this setting is on. */
    static const VkBool32 enabled = VK_TRUE;
    static const VkLayerSettingEXT setting = {validation_layer, "validate_sync", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1,
                                              &enabled};
    static const char *const layers[] = {validation_layer};
    static const char *const extensions[] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME, VK_EXT_LAYER_SETTINGS_EXTENSION_NAME};
    const VkLayerSettingsCreateInfoEXT settings = {
        .sType = VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT,
        .settingCount = 1,
        .pSettings = &setting,
    };
    /* This messenger reports the messages of vkCreateInstance and vkDestroyInstance. */
    VkDebugUtilsMessengerCreateInfoEXT messenger_info = emp_gpu_messenger_info();
    messenger_info.pNext = &settings;
    const VkApplicationInfo application = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pEngineName = "Empennage",
        .apiVersion = VK_API_VERSION_1_3,
    };
    const VkInstanceCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pNext = validation ? &messenger_info : NULL,
        .pApplicationInfo = &application,
        .enabledLayerCount = validation ? sizeof(layers) / sizeof(layers[0]) : 0U,
        .ppEnabledLayerNames = layers,
        .enabledExtensionCount = validation ? sizeof(extensions) / sizeof(extensions[0]) : 0U,
        .ppEnabledExtensionNames = extensions,
    };
    const VkResult result = emp_vk.CreateInstance(&info, NULL, &gpu.instance);
    if (result == VK_ERROR_INCOMPATIBLE_DRIVER) {
        emp_log(EMP_LOG_ERROR, "The system has no Vulkan driver.");
        return EMP_ERROR_NO_VULKAN;
    }
    return emp_gpu_check(result, "vkCreateInstance");
}

static emp_result_t start_instance(bool validation)
{
    uint32_t version = 0;
    emp_result_t result = emp_gpu_check(emp_vk.EnumerateInstanceVersion(&version), "vkEnumerateInstanceVersion");
    if (result != EMP_OK) {
        return result;
    }
    if (version < VK_API_VERSION_1_3) {
        emp_log(EMP_LOG_ERROR, "The Vulkan library supports only Vulkan %u.%u. Empennage needs Vulkan 1.3.",
                VK_API_VERSION_MAJOR(version), VK_API_VERSION_MINOR(version));
        return EMP_ERROR_NO_VULKAN;
    }
    const bool use_layer = validation && has_validation_layer();
    if (validation && !use_layer) {
        emp_log(EMP_LOG_ERROR, EMP_VALIDATION_PREFIX "The layer %s is not installed.", validation_layer);
    }
    result = make_instance(use_layer);
    if (result == EMP_OK) {
        result = emp_gpu_load_instance(gpu.instance, use_layer);
    }
    if (result == EMP_OK && use_layer) {
        const VkDebugUtilsMessengerCreateInfoEXT info = emp_gpu_messenger_info();
        result = emp_gpu_check(emp_vk.CreateDebugUtilsMessengerEXT(gpu.instance, &info, NULL, &messenger),
                               "vkCreateDebugUtilsMessengerEXT");
    }
    return result;
}

/* --- Device --- */

/* Returns the first queue family that draws, or QUEUE_FAMILIES_MAX. */
static uint32_t find_queue_family(VkPhysicalDevice device)
{
    VkQueueFamilyProperties families[QUEUE_FAMILIES_MAX];
    uint32_t count = QUEUE_FAMILIES_MAX;
    emp_vk.GetPhysicalDeviceQueueFamilyProperties(device, &count, families);
    for (uint32_t i = 0; i < count; i++) {
        if ((families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0U) {
            return i;
        }
    }
    return QUEUE_FAMILIES_MAX;
}

/* Returns 0 for a device that Empennage cannot use. A larger number is a better device. */
static unsigned int rate_device(VkPhysicalDevice device)
{
    VkPhysicalDeviceProperties properties;
    emp_vk.GetPhysicalDeviceProperties(device, &properties);
    if (properties.apiVersion < VK_API_VERSION_1_3 || find_queue_family(device) == QUEUE_FAMILIES_MAX) {
        return 0;
    }
    switch (properties.deviceType) {
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
        return 4;
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
        return 3;
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
        return 2;
    default:
        return 1; /* Usually this is a driver that draws with the CPU. */
    }
}

static void log_unusable_device(VkPhysicalDevice device)
{
    VkPhysicalDeviceProperties properties;
    emp_vk.GetPhysicalDeviceProperties(device, &properties);
    if (properties.apiVersion < VK_API_VERSION_1_3) {
        emp_log(EMP_LOG_ERROR, "The GPU \"%s\" supports only Vulkan %u.%u. Empennage needs Vulkan 1.3.",
                properties.deviceName, VK_API_VERSION_MAJOR(properties.apiVersion),
                VK_API_VERSION_MINOR(properties.apiVersion));
    } else {
        emp_log(EMP_LOG_ERROR, "The GPU \"%s\" cannot draw.", properties.deviceName);
    }
}

static emp_result_t select_device(void)
{
    VkPhysicalDevice devices[DEVICES_MAX];
    uint32_t count = DEVICES_MAX;
    const emp_result_t result =
        emp_gpu_check(emp_vk.EnumeratePhysicalDevices(gpu.instance, &count, devices), "vkEnumeratePhysicalDevices");
    if (result != EMP_OK) {
        return result;
    }
    unsigned int best_rating = 0;
    for (uint32_t i = 0; i < count; i++) {
        const unsigned int rating = rate_device(devices[i]);
        if (rating > best_rating) {
            best_rating = rating;
            gpu.physical_device = devices[i];
        }
    }
    if (best_rating > 0U) {
        return EMP_OK;
    }
    if (count == 0U) {
        emp_log(EMP_LOG_ERROR, "The system has no Vulkan driver.");
    }
    for (uint32_t i = 0; i < count; i++) {
        log_unusable_device(devices[i]);
    }
    return EMP_ERROR_NO_VULKAN;
}

static emp_result_t make_device(void)
{
    VkPhysicalDeviceFeatures available;
    emp_vk.GetPhysicalDeviceFeatures(gpu.physical_device, &available);
    gpu.dual_source_blending = available.dualSrcBlend == VK_TRUE && !hides_dual_source;
    gpu.queue_family = find_queue_family(gpu.physical_device);

    /* Each device with Vulkan 1.3 has these three features. */
    VkPhysicalDeviceVulkan13Features features_1_3 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .synchronization2 = VK_TRUE,
        .dynamicRendering = VK_TRUE,
    };
    VkPhysicalDeviceVulkan12Features features_1_2 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,
        .pNext = &features_1_3,
        .timelineSemaphore = VK_TRUE,
    };
    const VkPhysicalDeviceFeatures features = {.dualSrcBlend = gpu.dual_source_blending ? VK_TRUE : VK_FALSE};
    const float priority = 1.0f;
    const VkDeviceQueueCreateInfo queue = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = gpu.queue_family,
        .queueCount = 1,
        .pQueuePriorities = &priority,
    };
    const VkDeviceCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &features_1_2,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &queue,
        .pEnabledFeatures = &features,
    };
    emp_result_t result =
        emp_gpu_check(emp_vk.CreateDevice(gpu.physical_device, &info, NULL, &gpu.device), "vkCreateDevice");
    if (result == EMP_OK) {
        result = emp_gpu_load_device(gpu.device);
    }
    if (result == EMP_OK) {
        emp_vk.GetDeviceQueue(gpu.device, gpu.queue_family, 0, &gpu.queue);
    }
    return result;
}

static void read_info(void)
{
    VkPhysicalDeviceDriverProperties driver = {.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES};
    VkPhysicalDeviceProperties2 device = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
        .pNext = &driver,
    };
    emp_vk.GetPhysicalDeviceProperties2(gpu.physical_device, &device);
    gpu.texture_size_max = device.properties.limits.maxImageDimension2D;

    gpu_info = (emp_renderer_info_t){
        .renderer = EMP_RENDERER_VULKAN,
        .dual_source_blending = gpu.dual_source_blending,
    };
    (void)snprintf(gpu_info.device, sizeof(gpu_info.device), "%s", device.properties.deviceName);
    /* The two limits together are smaller than the size of the text. */
    (void)snprintf(gpu_info.driver, sizeof(gpu_info.driver), "%.80s %.160s", driver.driverName, driver.driverInfo);
    emp_log(EMP_LOG_INFO, "GPU: %s, Vulkan %u.%u, driver: %s, dual-source blending: %s", gpu_info.device,
            VK_API_VERSION_MAJOR(device.properties.apiVersion), VK_API_VERSION_MINOR(device.properties.apiVersion),
            gpu_info.driver, gpu.dual_source_blending ? "yes" : "no");
}

/* --- Start and stop --- */

emp_result_t emp_gpu_start(const emp_config_t *config)
{
    emp_gpu_messages_start();
    emp_result_t result = emp_gpu_load_library();
    if (result == EMP_OK) {
        result = start_instance(config->vulkan_validation);
    }
    if (result == EMP_OK) {
        result = select_device();
    }
    if (result == EMP_OK) {
        result = make_device();
    }
    hides_dual_source = false;
    if (result == EMP_OK) {
        emp_gpu_memory_start();
        result = emp_gpu_queue_start();
    }
    if (result == EMP_OK) {
        result = emp_gpu_upload_start();
    }
    if (result == EMP_OK) {
        result = emp_gpu_textures_start();
    }
    if (result != EMP_OK) {
        emp_gpu_stop();
        return result;
    }
    read_info();
    emp_gpu_messages_log();
    return EMP_OK;
}

/* A failed start also calls this function, thus each object can be missing. */
void emp_gpu_stop(void)
{
    if (gpu.device != NULL && emp_vk.DestroyDevice != NULL) {
        emp_gpu_textures_stop();
        emp_gpu_upload_stop();
        emp_gpu_queue_stop();
        emp_gpu_memory_stop();
        emp_vk.DestroyDevice(gpu.device, NULL);
    }
    if (messenger != VK_NULL_HANDLE) {
        emp_vk.DestroyDebugUtilsMessengerEXT(gpu.instance, messenger, NULL);
        messenger = VK_NULL_HANDLE;
    }
    if (gpu.instance != NULL && emp_vk.DestroyInstance != NULL) {
        emp_vk.DestroyInstance(gpu.instance, NULL);
    }
    gpu = (emp_gpu_device_t){0};
    gpu_info = (emp_renderer_info_t){0};
    emp_gpu_messages_stop();
}

emp_result_t emp_gpu_restart(void)
{
    return EMP_ERROR_NOT_SUPPORTED;
}

const emp_gpu_device_t *emp_gpu_device(void)
{
    return gpu.device != NULL ? &gpu : NULL;
}

PFN_vkVoidFunction emp_gpu_function(const char *name)
{
    return gpu.device != NULL ? emp_vk.GetDeviceProcAddr(gpu.device, name) : NULL;
}

void emp_gpu_get_info(emp_renderer_info_t *info)
{
    *info = gpu_info;
}

void emp_gpu_simulate_reset(void)
{
}

void emp_gpu_simulate_no_dual_source(void)
{
    hides_dual_source = true;
}
