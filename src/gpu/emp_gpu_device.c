/* Starts Vulkan and selects the GPU. */

#include "gpu_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/render_driver.h>
#include <emp_internal/vulkan_surface.h>

#include <stdio.h>
#include <string.h>

enum {
    DEVICES_MAX = 16,
    QUEUE_FAMILIES_MAX = 32,
    WINDOW_EXTENSIONS_MAX = 8 /* SDL3 needs 2 or 3. */
};

static const char validation_layer[] = "VK_LAYER_KHRONOS_validation";

static emp_gpu_device_t gpu;
static emp_config_t start_config; /* for emp_gpu_restart */
static emp_renderer_info_t gpu_info;
static VkDebugUtilsMessengerEXT messenger;
static bool hides_dual_source; /* A test called emp_gpu_simulate_no_dual_source. */
static bool has_windows;       /* The app can open windows of the system. */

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

static emp_result_t make_instance(bool validation, const char *const *window_extensions, uint32_t window_extension_count)
{
    /* The layer examines the barriers between GPU commands only if this setting is on. */
    static const VkBool32 enabled = VK_TRUE;
    static const VkLayerSettingEXT setting = {validation_layer, "validate_sync", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1,
                                              &enabled};
    static const char *const layers[] = {validation_layer};
    const char *extensions[WINDOW_EXTENSIONS_MAX + 2] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
                                                         VK_EXT_LAYER_SETTINGS_EXTENSION_NAME};
    uint32_t extension_count = validation ? 2U : 0U;
    for (uint32_t i = 0; i < window_extension_count; i++) {
        extensions[extension_count] = window_extensions[i];
        extension_count++;
    }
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
        .enabledExtensionCount = extension_count,
        .ppEnabledExtensionNames = extensions,
    };
    const VkResult result = emp_vk.CreateInstance(&info, NULL, &gpu.instance);
    if (result == VK_ERROR_INCOMPATIBLE_DRIVER) {
        emp_log(emp_log_failure_level(), "The system has no Vulkan driver.");
        return EMP_ERROR_NO_VULKAN;
    }
    return emp_gpu_check(result, "vkCreateInstance");
}

static emp_result_t start_instance(bool validation)
{
    const char *const *window_extensions = NULL;
    uint32_t window_extension_count = 0;
    const emp_result_t window_result = emp_vulkan_window_extensions(&window_extensions, &window_extension_count);
    if (window_result != EMP_OK) {
        return window_result;
    }
    emp_assert(window_extension_count <= WINDOW_EXTENSIONS_MAX, "SDL3 needs only some extensions.");
    window_extension_count = window_extension_count < WINDOW_EXTENSIONS_MAX ? window_extension_count
                                                                            : (uint32_t)WINDOW_EXTENSIONS_MAX;
    has_windows = window_extension_count > 0U;
    uint32_t version = 0;
    emp_result_t result = emp_gpu_check(emp_vk.EnumerateInstanceVersion(&version), "vkEnumerateInstanceVersion");
    if (result != EMP_OK) {
        return result;
    }
    if (version < VK_API_VERSION_1_3) {
        emp_log(emp_log_failure_level(), "The Vulkan library supports only Vulkan %u.%u. Empennage needs Vulkan 1.3.",
                VK_API_VERSION_MAJOR(version), VK_API_VERSION_MINOR(version));
        return EMP_ERROR_NO_VULKAN;
    }
    const bool use_layer = validation && has_validation_layer();
    if (validation && !use_layer) {
        emp_log(EMP_LOG_ERROR, EMP_VALIDATION_PREFIX "The layer %s is not installed.", validation_layer);
    }
    result = make_instance(use_layer, window_extensions, window_extension_count);
    if (result == EMP_OK) {
        result = emp_gpu_load_instance(gpu.instance, use_layer, has_windows);
    }
    if (result == EMP_OK && use_layer) {
        const VkDebugUtilsMessengerCreateInfoEXT info = emp_gpu_messenger_info();
        result = emp_gpu_check(emp_vk.CreateDebugUtilsMessengerEXT(gpu.instance, &info, NULL, &messenger),
                               "vkCreateDebugUtilsMessengerEXT");
    }
    return result;
}

/* --- Device --- */

/* Returns true for a device that can make a swapchain. */
static bool has_swapchains(VkPhysicalDevice device)
{
    uint32_t count = 0;
    if (emp_gpu_check(emp_vk.EnumerateDeviceExtensionProperties(device, NULL, &count, NULL),
                      "vkEnumerateDeviceExtensionProperties") != EMP_OK ||
        count == 0U) {
        return false;
    }
    VkExtensionProperties *extensions = emp_alloc_zeroed(count, sizeof(*extensions));
    if (extensions == NULL) {
        return false;
    }
    bool found = false;
    if (emp_gpu_check(emp_vk.EnumerateDeviceExtensionProperties(device, NULL, &count, extensions),
                      "vkEnumerateDeviceExtensionProperties") == EMP_OK) {
        for (uint32_t i = 0; i < count && !found; i++) {
            found = strcmp(extensions[i].extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0;
        }
    }
    emp_free(extensions);
    return found;
}

/* Returns the first queue family that draws and shows images in windows, or QUEUE_FAMILIES_MAX. */
static uint32_t find_queue_family(VkPhysicalDevice device)
{
    VkQueueFamilyProperties families[QUEUE_FAMILIES_MAX];
    uint32_t count = QUEUE_FAMILIES_MAX;
    emp_vk.GetPhysicalDeviceQueueFamilyProperties(device, &count, families);
    for (uint32_t i = 0; i < count; i++) {
        if ((families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0U && emp_vulkan_can_present(gpu.instance, device, i)) {
            return i;
        }
    }
    return QUEUE_FAMILIES_MAX;
}

/* Returns 0 for a device that Empennage cannot use. A larger number is a better device. */
static unsigned int rate_device(VkPhysicalDevice device, bool accepts_cpu)
{
    VkPhysicalDeviceProperties properties;
    emp_vk.GetPhysicalDeviceProperties(device, &properties);
    if (properties.apiVersion < VK_API_VERSION_1_3 || find_queue_family(device) == QUEUE_FAMILIES_MAX ||
        (has_windows && !has_swapchains(device))) {
        return 0;
    }
    switch (properties.deviceType) {
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
        return 5;
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
        return 4;
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
        return 3;
    case VK_PHYSICAL_DEVICE_TYPE_CPU:
        return accepts_cpu ? 1U : 0U;
    default:
        return 2;
    }
}

static void log_unusable_device(VkPhysicalDevice device)
{
    VkPhysicalDeviceProperties properties;
    emp_vk.GetPhysicalDeviceProperties(device, &properties);
    if (properties.apiVersion < VK_API_VERSION_1_3) {
        emp_log(emp_log_failure_level(), "The GPU \"%s\" supports only Vulkan %u.%u. Empennage needs Vulkan 1.3.",
                properties.deviceName, VK_API_VERSION_MAJOR(properties.apiVersion),
                VK_API_VERSION_MINOR(properties.apiVersion));
    } else if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) {
        emp_log(emp_log_failure_level(), "The Vulkan driver \"%s\" draws with the CPU. Empennage needs a GPU.",
                properties.deviceName);
    } else {
        emp_log(emp_log_failure_level(), "The GPU \"%s\" cannot %s.", properties.deviceName,
                has_windows ? "show images in a window" : "draw");
    }
}

/* docs/renderers.md has the measurements: the software renderer of LVGL is faster than a driver that draws with the CPU. */
static emp_result_t select_device(bool accepts_cpu)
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
        const unsigned int rating = rate_device(devices[i], accepts_cpu);
        if (rating > best_rating) {
            best_rating = rating;
            gpu.physical_device = devices[i];
        }
    }
    if (best_rating > 0U) {
        return EMP_OK;
    }
    if (count == 0U) {
        emp_log(emp_log_failure_level(), "The system has no Vulkan driver.");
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
    static const char *const extensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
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
        .enabledExtensionCount = has_windows ? 1U : 0U,
        .ppEnabledExtensionNames = extensions,
        .pEnabledFeatures = &features,
    };
    emp_result_t result =
        emp_gpu_check(emp_vk.CreateDevice(gpu.physical_device, &info, NULL, &gpu.device), "vkCreateDevice");
    if (result == EMP_OK) {
        result = emp_gpu_load_device(gpu.device, has_windows);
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

/* Selects the GPU of the instance and starts it. The caller calls stop_vulkan after an error. */
static emp_result_t start_device(void)
{
    emp_gpu_set_lost(false);
    emp_result_t result = select_device(start_config.renderer == EMP_RENDERER_VULKAN && emp_vulkan_accepts_cpu());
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
    if (result == EMP_OK) {
        emp_gpu_pipeline_cache_start();
        read_info();
        emp_gpu_messages_log();
    }
    return result;
}

/* The instance stays. */
static void stop_device(void)
{
    if (gpu.device != NULL && emp_vk.DestroyDevice != NULL) {
        emp_gpu_pipeline_cache_stop();
        emp_gpu_textures_stop();
        emp_gpu_upload_stop();
        emp_gpu_queue_stop();
        emp_gpu_memory_stop();
        emp_vk.DestroyDevice(gpu.device, NULL);
    }
    gpu = (emp_gpu_device_t){.instance = gpu.instance};
    gpu_info = (emp_renderer_info_t){0};
}

/* A failed start also calls this function, thus each object can be missing. */
static void stop_vulkan(void)
{
    stop_device();
    if (messenger != VK_NULL_HANDLE) {
        emp_vk.DestroyDebugUtilsMessengerEXT(gpu.instance, messenger, NULL);
        messenger = VK_NULL_HANDLE;
    }
    if (gpu.instance != NULL && emp_vk.DestroyInstance != NULL) {
        emp_vk.DestroyInstance(gpu.instance, NULL);
    }
    gpu = (emp_gpu_device_t){0};
    emp_gpu_messages_stop();
}

static emp_result_t start_vulkan(void)
{
    emp_gpu_messages_start();
    emp_result_t result = emp_gpu_load_library();
    if (result == EMP_OK) {
        result = start_instance(start_config.vulkan_validation);
    }
    if (result == EMP_OK) {
        result = start_device();
    }
    if (result != EMP_OK) {
        stop_vulkan();
    }
    return result;
}

emp_result_t emp_gpu_start(const emp_config_t *config)
{
    start_config = *config;
    start_config.pipeline_cache_file = NULL; /* The text of the app can end after emp_start. */
    emp_gpu_pipeline_cache_set_file(config->pipeline_cache_file);
    const emp_result_t result = start_vulkan();
    if (result != EMP_OK) {
        emp_gpu_pipeline_cache_set_file(NULL);
    }
    return result;
}

void emp_gpu_stop(void)
{
    stop_vulkan();
    emp_gpu_pipeline_cache_set_file(NULL);
}

/* Programs that record or draw over other windows add a layer to Vulkan, and such a layer can lose memory with each new
 * instance (measured: 26 MB). Thus the instance stays if this is possible. */
emp_result_t emp_gpu_restart(bool new_instance)
{
    const emp_renderer_info_t old_info = gpu_info;
    emp_result_t result = EMP_OK;
    if (new_instance || gpu.instance == NULL) {
        stop_vulkan();
        result = start_vulkan();
    } else {
        stop_device();
        result = start_device();
        if (result != EMP_OK) {
            stop_vulkan();
        }
    }
    if (result != EMP_OK) {
        gpu_info = old_info; /* The platform module reads it to open a window for Vulkan, also until the next try. */
    }
    return result;
}

emp_result_t emp_gpu_check_device(void)
{
    uint64_t submission = 0;
    const emp_result_t result = emp_gpu_completed_submission(&submission);
    return emp_gpu_is_lost() ? EMP_ERROR_GPU_LOST : result;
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
    emp_gpu_set_lost(true);
}

void emp_gpu_simulate_no_dual_source(void)
{
    hides_dual_source = true;
}
