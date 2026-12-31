/* Writes the private memory of the process after each step of a start. docs/benchmark.md has the results.
 *
 *   empennage_memory driver      only Vulkan, without Empennage: the memory of the GPU driver
 *   empennage_memory vulkan      Empennage with the Vulkan renderer
 *   empennage_memory software    Empennage with the software renderer
 *
 * With --limit <MB>, "vulkan" and "software" return the exit code 2 if the last step uses more memory.
 *
 * One process can measure only one of them, because a driver does not release all of its memory. */

#include "computer.h"

#include <emp_internal/gpu.h>
#include <emp_internal/platform.h>
#include <empennage/empennage.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan_core.h>

enum { EXIT_ABOVE_LIMIT = 2 };

static uint64_t last_memory;

static void write_step(const char *step)
{
    static const double mebibyte = 1024.0 * 1024.0;
    const uint64_t memory = computer_private_memory();
    (void)printf("| %s | %.1f | %+.1f |\n", step, (double)memory / mebibyte,
                 ((double)memory - (double)last_memory) / mebibyte);
    last_memory = memory;
}

/* --- Only the driver --- */

static PFN_vkGetInstanceProcAddr get_function;

static VkInstance make_instance(void)
{
    const PFN_vkCreateInstance create = (PFN_vkCreateInstance)get_function(NULL, "vkCreateInstance");
    const VkApplicationInfo app = {.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3};
    const VkInstanceCreateInfo info = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app};
    VkInstance instance = VK_NULL_HANDLE;
    return create != NULL && create(&info, NULL, &instance) == VK_SUCCESS ? instance : VK_NULL_HANDLE;
}

/* Returns the first GPU that is a separate card, or the first device. */
static VkPhysicalDevice find_gpu(VkInstance instance)
{
    enum { DEVICES_MAX = 16 };
    const PFN_vkEnumeratePhysicalDevices enumerate =
        (PFN_vkEnumeratePhysicalDevices)get_function(instance, "vkEnumeratePhysicalDevices");
    const PFN_vkGetPhysicalDeviceProperties get_properties =
        (PFN_vkGetPhysicalDeviceProperties)get_function(instance, "vkGetPhysicalDeviceProperties");
    VkPhysicalDevice devices[DEVICES_MAX];
    uint32_t count = DEVICES_MAX;
    if (enumerate == NULL || get_properties == NULL || enumerate(instance, &count, devices) < VK_SUCCESS || count == 0U) {
        return VK_NULL_HANDLE;
    }
    uint32_t selected = 0;
    VkPhysicalDeviceProperties properties = {0};
    for (uint32_t i = 0; i < count; i++) {
        get_properties(devices[i], &properties);
        if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            selected = i;
            break;
        }
    }
    get_properties(devices[selected], &properties);
    (void)printf("GPU: %s\n\n| Step | MB | Change |\n| --- | --- | --- |\n", properties.deviceName);
    return devices[selected];
}

static VkDevice make_device(VkInstance instance, VkPhysicalDevice gpu)
{
    const PFN_vkCreateDevice create = (PFN_vkCreateDevice)get_function(instance, "vkCreateDevice");
    static const float priority = 1.0f;
    const VkDeviceQueueCreateInfo queue = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueCount = 1, .pQueuePriorities = &priority};
    const VkDeviceCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, .queueCreateInfoCount = 1, .pQueueCreateInfos = &queue};
    VkDevice device = VK_NULL_HANDLE;
    return create != NULL && create(gpu, &info, NULL, &device) == VK_SUCCESS ? device : VK_NULL_HANDLE;
}

/* The process ends after the measurement, thus nothing is destroyed. */
static int measure_driver(void)
{
    last_memory = computer_private_memory();
    if (!SDL_Init(SDL_INIT_VIDEO) || !SDL_Vulkan_LoadLibrary(NULL)) {
        (void)fprintf(stderr, "Vulkan is not available: %s\n", SDL_GetError());
        return EXIT_FAILURE;
    }
    get_function = (PFN_vkGetInstanceProcAddr)SDL_Vulkan_GetVkGetInstanceProcAddr();
    const uint64_t library_memory = computer_private_memory();
    const VkInstance instance = get_function != NULL ? make_instance() : VK_NULL_HANDLE;
    const uint64_t instance_memory = computer_private_memory();
    const VkPhysicalDevice gpu = instance != VK_NULL_HANDLE ? find_gpu(instance) : VK_NULL_HANDLE;
    if (gpu == VK_NULL_HANDLE) {
        (void)fprintf(stderr, "No GPU with Vulkan is available.\n");
        return EXIT_FAILURE;
    }
    static const double mebibyte = 1024.0 * 1024.0;
    (void)printf("| SDL3 and the Vulkan library | %.1f | |\n| Instance | %.1f | %+.1f |\n",
                 (double)library_memory / mebibyte, (double)instance_memory / mebibyte,
                 ((double)instance_memory - (double)library_memory) / mebibyte);
    last_memory = instance_memory;
    if (make_device(instance, gpu) == VK_NULL_HANDLE) {
        (void)fprintf(stderr, "The driver made no device.\n");
        return EXIT_FAILURE;
    }
    write_step("Device");
    return EXIT_SUCCESS;
}

/* --- Empennage --- */

static emp_result_t show_button(void)
{
    enum { STEPS = 30, STEP_MS = 16 };
    emp_window_t *window = NULL;
    emp_result_t result = emp_window_open(&(emp_window_desc_t){.title = "Memory", .width = 320, .height = 200}, &window);
    if (result != EMP_OK) {
        return result;
    }
    write_step("Window");
    if (emp_button_create(emp_window_screen(window), &(emp_button_desc_t){.text = "Save"}) == NULL) {
        return emp_last_error();
    }
    for (int i = 0; i < STEPS && result == EMP_OK; i++) {
        result = emp_platform_step(STEP_MS);
    }
    write_step("First images with a button");
    (void)printf("| GPU memory that Empennage reserved | %.1f | |\n", (double)emp_gpu_reserved_memory() / 1048576.0);
    return result;
}

static int measure_empennage(emp_renderer_t renderer)
{
    (void)printf("| Step | MB | Change |\n| --- | --- | --- |\n");
    write_step("Start of the program");
    /* The window must not take the keyboard focus from the user. */
    (void)SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0");
    emp_result_t result = emp_start(&(emp_config_t){.renderer = renderer});
    if (result == EMP_OK) {
        write_step("emp_start");
        result = show_button();
        (void)emp_stop();
    }
    if (result != EMP_OK) {
        (void)fprintf(stderr, "The measurement stopped: %s\n", emp_result_text(result));
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

/* --- Limit --- */

/* Reads a limit in MB. Returns 0 if the text is not a number from 1 to 1000000. */
static uint64_t read_limit(const char *text)
{
    static const long maximum = 1000000;
    char *end = NULL;
    const long number = strtol(text, &end, 10); /* A number that is too large gives LONG_MAX. */
    return end != text && *end == '\0' && number >= 1 && number <= maximum ? (uint64_t)number : 0U;
}

/* Compares the memory of the last step. A limit of 0 is no limit. */
static int check_limit(uint64_t limit)
{
    static const uint64_t mebibyte = 1024U * 1024U;
    if (limit == 0U) {
        return EXIT_SUCCESS;
    }
    if (last_memory == 0U) {
        (void)fprintf(stderr, "The system gives no value for the private memory, thus the limit has no effect.\n");
        return EXIT_FAILURE;
    }
    const bool above = last_memory > limit * mebibyte;
    (void)fprintf(above ? stderr : stdout, "\nThe private memory of %.2f MB is %s the limit of %llu MB.\n",
                  (double)last_memory / (double)mebibyte, above ? "above" : "not above", (unsigned long long)limit);
    return above ? EXIT_ABOVE_LIMIT : EXIT_SUCCESS;
}

int main(int count, char **arguments)
{
    const char *mode = count == 2 || count == 4 ? arguments[1] : "";
    const bool has_limit = count == 4;
    const uint64_t limit = has_limit && strcmp(arguments[2], "--limit") == 0 ? read_limit(arguments[3]) : 0U;
    const bool valid = !has_limit || limit > 0U;
    if (!has_limit && strcmp(mode, "driver") == 0) {
        return measure_driver();
    }
    const bool vulkan = strcmp(mode, "vulkan") == 0;
    if (valid && (vulkan || strcmp(mode, "software") == 0)) {
        const int result = measure_empennage(vulkan ? EMP_RENDERER_VULKAN : EMP_RENDERER_SOFTWARE);
        return result == EXIT_SUCCESS ? check_limit(limit) : result;
    }
    (void)fprintf(stderr, "Usage: empennage_memory driver | vulkan [--limit <MB>] | software [--limit <MB>]\n");
    return EXIT_FAILURE;
}
