/* A Vulkan library for tests. It gives the calls of the app to the Vulkan library of the system and counts what the app does
 * with its windows. It can also act as a different system: a minimized window of Windows, a hidden window of Wayland, or a
 * driver with fewer functions. The validation layers see all real calls. */

#include "vulkan_faults.h"

#include <stddef.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#include <time.h>
#endif

static vulkan_spy_t spy;
static VkFence watch_fence; /* the fence of the last image of this window */
static uint64_t watch_time; /* The system gives the next image to the window of spy.watch at this time. */

static PFN_vkGetInstanceProcAddr real_instance_function;
static PFN_vkGetDeviceProcAddr real_device_function;
static PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR real_capabilities;
static PFN_vkGetPhysicalDeviceSurfaceFormatsKHR real_formats;
static PFN_vkGetPhysicalDeviceSurfacePresentModesKHR real_present_modes;
static PFN_vkCreateImage real_create_image;
static PFN_vkCreateSwapchainKHR real_create_swapchain;
static PFN_vkDestroySwapchainKHR real_destroy_swapchain;
static PFN_vkAcquireNextImageKHR real_acquire;
static PFN_vkWaitForFences real_wait_for_fences;
static PFN_vkQueuePresentKHR real_present;
static PFN_vkQueueSubmit2 real_submit;
static PFN_vkCmdBlitImage real_blit;

#if defined(_WIN32)

static PFN_vkGetInstanceProcAddr load_library(void)
{
    const HMODULE library = LoadLibraryA("vulkan-1.dll");
    PFN_vkGetInstanceProcAddr function = NULL;
    if (library != NULL) {
        const FARPROC address = GetProcAddress(library, "vkGetInstanceProcAddr");
        (void)memcpy(&function, &address, sizeof(function));
    }
    return function;
}

static void wait_time(uint64_t nanoseconds)
{
    Sleep((DWORD)(nanoseconds / 1000000U));
}

/* Returns nanoseconds. */
static uint64_t read_time(void)
{
    return (uint64_t)GetTickCount64() * 1000000U;
}

#else

static PFN_vkGetInstanceProcAddr load_library(void)
{
    void *library = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
    PFN_vkGetInstanceProcAddr function = NULL;
    if (library != NULL) {
        void *address = dlsym(library, "vkGetInstanceProcAddr");
        (void)memcpy(&function, &address, sizeof(function));
    }
    return function;
}

static void wait_time(uint64_t nanoseconds)
{
    const struct timespec time = {
        .tv_sec = (time_t)(nanoseconds / 1000000000U),
        .tv_nsec = (long)(nanoseconds % 1000000000U),
    };
    (void)nanosleep(&time, NULL);
}

/* Returns nanoseconds. */
static uint64_t read_time(void)
{
    struct timespec time = {0};
    (void)clock_gettime(CLOCK_MONOTONIC, &time);
    return (uint64_t)time.tv_sec * 1000000000U + (uint64_t)time.tv_nsec;
}

#endif

/* Returns true if this call must return the result of the test. */
static bool use_fault(vulkan_spy_fault_t *fault)
{
    if (fault->count == 0U) {
        return false;
    }
    if (fault->count != UINT32_MAX) {
        fault->count--;
    }
    return true;
}

/* --- Surface --- */

static VKAPI_ATTR VkResult VKAPI_CALL get_capabilities(VkPhysicalDevice device, VkSurfaceKHR surface,
                                                       VkSurfaceCapabilitiesKHR *capabilities)
{
    VkResult result = VK_SUCCESS;
    if (vulkan_fault("vkGetPhysicalDeviceSurfaceCapabilitiesKHR", &result)) {
        return result;
    }
    result = real_capabilities(device, surface, capabilities);
    if (spy.no_size) {
        capabilities->currentExtent = (VkExtent2D){0};
        capabilities->minImageExtent = (VkExtent2D){0};
        capabilities->maxImageExtent = (VkExtent2D){0};
    }
    if (spy.no_copy) {
        capabilities->supportedUsageFlags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    }
    return result;
}

static VKAPI_ATTR VkResult VKAPI_CALL get_formats(VkPhysicalDevice device, VkSurfaceKHR surface, uint32_t *count,
                                                  VkSurfaceFormatKHR *formats)
{
    VkResult result = VK_SUCCESS;
    if (vulkan_fault("vkGetPhysicalDeviceSurfaceFormatsKHR", &result)) {
        return result;
    }
    if (!spy.only_srgb) {
        return real_formats(device, surface, count, formats);
    }
    if (formats != NULL && *count > 0U) {
        formats[0] = (VkSurfaceFormatKHR){VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
    }
    *count = 1;
    return VK_SUCCESS;
}

static VKAPI_ATTR VkResult VKAPI_CALL get_present_modes(VkPhysicalDevice device, VkSurfaceKHR surface, uint32_t *count,
                                                        VkPresentModeKHR *modes)
{
    VkResult result = VK_SUCCESS;
    if (vulkan_fault("vkGetPhysicalDeviceSurfacePresentModesKHR", &result)) {
        return result;
    }
    result = real_present_modes(device, surface, count, modes);
    if (modes == NULL) {
        return result;
    }
    if (spy.only_fifo) {
        modes[0] = VK_PRESENT_MODE_FIFO_KHR;
        *count = 1;
    }
    spy.present_modes = 0;
    for (uint32_t i = 0; i < *count; i++) {
        spy.present_modes |= (uint32_t)modes[i] < 32U ? 1U << (uint32_t)modes[i] : 0U;
    }
    return result;
}

/* --- Textures --- */

static VKAPI_ATTR VkResult VKAPI_CALL create_image(VkDevice device, const VkImageCreateInfo *info,
                                                   const VkAllocationCallbacks *allocator, VkImage *image)
{
    VkResult result = VK_SUCCESS;
    if (vulkan_fault("vkCreateImage", &result)) {
        return result;
    }
    spy.textures += (info->usage & VK_IMAGE_USAGE_SAMPLED_BIT) != 0U ? 1U : 0U;
    return real_create_image(device, info, allocator, image);
}

/* --- Swapchain --- */

static VKAPI_ATTR VkResult VKAPI_CALL create_swapchain(VkDevice device, const VkSwapchainCreateInfoKHR *info,
                                                       const VkAllocationCallbacks *allocator, VkSwapchainKHR *swapchain)
{
    VkResult result = VK_SUCCESS;
    if (vulkan_fault("vkCreateSwapchainKHR", &result)) {
        return result;
    }
    result = real_create_swapchain(device, info, allocator, swapchain);
    if (result == VK_SUCCESS) {
        spy.swapchains++;
        spy.open_swapchains++;
        spy.newest_swapchain = *swapchain;
        if (info->oldSwapchain != VK_NULL_HANDLE && info->oldSwapchain == spy.watch.swapchain) {
            spy.watch.swapchain = *swapchain; /* The window has a new size. */
        }
        spy.swapchain = *info;
        spy.swapchain.pNext = NULL;
        spy.swapchain.pQueueFamilyIndices = NULL;
    }
    return result;
}

static VKAPI_ATTR void VKAPI_CALL destroy_swapchain(VkDevice device, VkSwapchainKHR swapchain,
                                                    const VkAllocationCallbacks *allocator)
{
    spy.open_swapchains -= swapchain != VK_NULL_HANDLE ? 1U : 0U;
    if (swapchain == spy.watch.swapchain) {
        /* After a new start of Vulkan, new objects can have the same handles. */
        spy.watch.swapchain = VK_NULL_HANDLE;
        watch_fence = VK_NULL_HANDLE;
    }
    real_destroy_swapchain(device, swapchain, allocator);
}

/* Waits for the next image of the slow window. Returns false if the time limit is shorter. */
static bool wait_for_watch(uint64_t timeout)
{
    const uint64_t time = read_time();
    if (spy.watch.period == 0U || time >= watch_time) {
        return true;
    }
    const uint64_t rest = watch_time - time;
    wait_time(rest < timeout ? rest : timeout);
    return rest <= timeout;
}

static VKAPI_ATTR VkResult VKAPI_CALL acquire_image(VkDevice device, VkSwapchainKHR swapchain, uint64_t timeout,
                                                    VkSemaphore semaphore, VkFence fence, uint32_t *index)
{
    spy.wait_limit = timeout;
    if (swapchain == spy.watch.swapchain) {
        watch_fence = fence;
        if (!spy.watch.is_late && !wait_for_watch(timeout)) {
            return timeout > 0U ? VK_TIMEOUT : VK_NOT_READY;
        }
    }
    if (!use_fault(&spy.acquire)) {
        return real_acquire(device, swapchain, timeout, semaphore, fence, index);
    }
    if (spy.acquire.result == VK_TIMEOUT) {
        wait_time(timeout);
        return timeout > 0U ? VK_TIMEOUT : VK_NOT_READY;
    }
    if (spy.acquire.result < VK_SUCCESS) {
        return spy.acquire.result;
    }
    const VkResult result = real_acquire(device, swapchain, timeout, semaphore, fence, index);
    return result == VK_SUCCESS ? spy.acquire.result : result;
}

static VKAPI_ATTR VkResult VKAPI_CALL wait_for_fences(VkDevice device, uint32_t count, const VkFence *fences,
                                                      VkBool32 wait_all, uint64_t timeout)
{
    const bool is_watched = spy.watch.is_late && count == 1U && fences[0] == watch_fence;
    spy.fence_wait_limit = timeout > spy.fence_wait_limit ? timeout : spy.fence_wait_limit;
    if (is_watched && !wait_for_watch(timeout)) {
        return VK_TIMEOUT;
    }
    VkResult result = real_wait_for_fences(device, count, fences, wait_all, timeout);
    (void)vulkan_fault("vkWaitForFences", &result);
    return result;
}

/* A present operation with the result "out of date" also waits for its semaphore, thus the real call is necessary. */
static VKAPI_ATTR VkResult VKAPI_CALL present_image(VkQueue queue, const VkPresentInfoKHR *info)
{
    const VkResult result = real_present(queue, info);
    if (info->pSwapchains[0] == spy.watch.swapchain) {
        spy.watch.presents += result >= VK_SUCCESS ? 1U : 0U;
        watch_time = read_time() + (uint64_t)spy.watch.period * 1000000U;
    }
    if (result < VK_SUCCESS) {
        return result;
    }
    if (!use_fault(&spy.present)) {
        spy.presents++;
        return result;
    }
    spy.presents += spy.present.result >= VK_SUCCESS ? 1U : 0U;
    return spy.present.result;
}

/* --- Commands --- */

static VKAPI_ATTR VkResult VKAPI_CALL submit(VkQueue queue, uint32_t count, const VkSubmitInfo2 *infos, VkFence fence)
{
    if (use_fault(&spy.submit)) {
        return spy.submit.result;
    }
    spy.submissions++;
    return real_submit(queue, count, infos, fence);
}

static VKAPI_ATTR void VKAPI_CALL blit_image(VkCommandBuffer commands, VkImage source, VkImageLayout source_layout,
                                             VkImage destination, VkImageLayout destination_layout, uint32_t count,
                                             const VkImageBlit *regions, VkFilter filter)
{
    for (uint32_t i = 0; i < count; i++) {
        const VkOffset3D *area = regions[i].dstOffsets;
        spy.copied_pixels += (uint64_t)(area[1].x - area[0].x) * (uint64_t)(area[1].y - area[0].y);
    }
    real_blit(commands, source, source_layout, destination, destination_layout, count, regions, filter);
}

/* --- Function addresses --- */

typedef struct replacement {
    const char *name;
    PFN_vkVoidFunction function;
    void *real; /* the place for the address of the real function */
} replacement_t;

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL get_device_function(VkDevice device, const char *name);

static const replacement_t instance_replacements[] = {
    {"vkGetDeviceProcAddr", (PFN_vkVoidFunction)get_device_function, &real_device_function},
    {"vkGetPhysicalDeviceSurfaceCapabilitiesKHR", (PFN_vkVoidFunction)get_capabilities, &real_capabilities},
    {"vkGetPhysicalDeviceSurfaceFormatsKHR", (PFN_vkVoidFunction)get_formats, &real_formats},
    {"vkGetPhysicalDeviceSurfacePresentModesKHR", (PFN_vkVoidFunction)get_present_modes, &real_present_modes},
};

static const replacement_t device_replacements[] = {
    {"vkCreateImage", (PFN_vkVoidFunction)create_image, &real_create_image},
    {"vkCreateSwapchainKHR", (PFN_vkVoidFunction)create_swapchain, &real_create_swapchain},
    {"vkDestroySwapchainKHR", (PFN_vkVoidFunction)destroy_swapchain, &real_destroy_swapchain},
    {"vkAcquireNextImageKHR", (PFN_vkVoidFunction)acquire_image, &real_acquire},
    {"vkWaitForFences", (PFN_vkVoidFunction)wait_for_fences, &real_wait_for_fences},
    {"vkQueuePresentKHR", (PFN_vkVoidFunction)present_image, &real_present},
    {"vkQueueSubmit2", (PFN_vkVoidFunction)submit, &real_submit},
    {"vkCmdBlitImage", (PFN_vkVoidFunction)blit_image, &real_blit},
};

/* Keeps the address of the real function and returns the function of this file. */
static PFN_vkVoidFunction replace(const replacement_t *entries, size_t count, const char *name, PFN_vkVoidFunction real)
{
    for (size_t i = 0; i < count && real != NULL; i++) {
        if (strcmp(entries[i].name, name) == 0) {
            (void)memcpy(entries[i].real, &real, sizeof(real));
            return entries[i].function;
        }
    }
    return vulkan_fault_replace(name, real);
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL get_device_function(VkDevice device, const char *name)
{
    return replace(device_replacements, sizeof(device_replacements) / sizeof(device_replacements[0]), name,
                   real_device_function(device, name));
}

/* The two functions that the library exports */
VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance instance, const char *name);

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance instance, const char *name)
{
    if (real_instance_function == NULL) {
        real_instance_function = load_library();
    }
    if (real_instance_function == NULL) {
        return NULL;
    }
    return replace(instance_replacements, sizeof(instance_replacements) / sizeof(instance_replacements[0]), name,
                   real_instance_function(instance, name));
}

vulkan_spy_t *emp_test_vulkan_spy(void)
{
    return &spy;
}
