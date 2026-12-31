#include "vulkan_timer.h"

#include <stddef.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#endif

/* The app has two frames in flight. A slot is used again after so many command buffers that the GPU completed it. */
enum { SLOT_COUNT = 64, QUERIES_IN_SLOT = 2 };

typedef struct slot {
    VkCommandBuffer commands;
    uint32_t frame;
    bool is_open; /* The commands have only the first timestamp. */
    bool is_full; /* The commands have both timestamps, and nobody read them. */
} slot_t;

static void collect_all(void);

static vulkan_timer_t timer = {.collect = collect_all};
static slot_t slots[SLOT_COUNT];
static uint32_t next_slot;

static VkInstance instance_of_app;
static VkDevice device_of_app;
static VkQueryPool queries;
static double nanoseconds_per_tick;
static uint64_t tick_mask; /* A queue can have fewer than 64 valid bits. */

static PFN_vkGetInstanceProcAddr real_instance_function;
static PFN_vkGetDeviceProcAddr real_device_function;
static PFN_vkCreateDevice real_create_device;
static PFN_vkDestroyDevice real_destroy_device;
static PFN_vkDeviceWaitIdle real_wait_idle;
static PFN_vkBeginCommandBuffer real_begin;
static PFN_vkEndCommandBuffer real_end;
static PFN_vkQueueSubmit2 real_submit;
static PFN_vkWaitSemaphores real_wait_semaphores;
static PFN_vkCreateSwapchainKHR real_create_swapchain;
static PFN_vkAcquireNextImageKHR real_acquire;
static PFN_vkQueuePresentKHR real_present;
static PFN_vkCreateShaderModule real_create_shader;
static PFN_vkCreatePipelineLayout real_create_layout;
static PFN_vkCreateGraphicsPipelines real_create_pipelines;
/* The app does not use these functions. */
static PFN_vkCreateQueryPool create_queries;
static PFN_vkDestroyQueryPool destroy_queries;
static PFN_vkGetQueryPoolResults read_queries;
static PFN_vkCmdResetQueryPool reset_queries;
static PFN_vkCmdWriteTimestamp2 write_timestamp;

static PFN_vkGetInstanceProcAddr load_library(void)
{
    PFN_vkGetInstanceProcAddr function = NULL;
#if defined(_WIN32)
    const HMODULE library = LoadLibraryA("vulkan-1.dll");
    const FARPROC address = library != NULL ? GetProcAddress(library, "vkGetInstanceProcAddr") : NULL;
#else
    void *library = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
    void *address = library != NULL ? dlsym(library, "vkGetInstanceProcAddr") : NULL;
#endif
    (void)memcpy(&function, &address, sizeof(function));
    return function;
}

static uint64_t now(void)
{
    return timer.clock != NULL ? timer.clock() : 0U;
}

static uint64_t wall_now(void)
{
    return timer.wall_clock != NULL ? timer.wall_clock() : 0U;
}

/* Keeps the first time only. */
static void keep_first(uint64_t *time)
{
    if (*time == 0U) {
        *time = wall_now();
    }
}

/* --- Timestamps --- */

static void read_slot(slot_t *slot, uint32_t index)
{
    uint64_t ticks[QUERIES_IN_SLOT] = {0};
    const VkResult result = read_queries(device_of_app, queries, index * QUERIES_IN_SLOT, QUERIES_IN_SLOT,
                                         sizeof(ticks), ticks, sizeof(ticks[0]), VK_QUERY_RESULT_64_BIT);
    if (result == VK_SUCCESS && slot->frame < VULKAN_TIMER_FRAMES_MAX) {
        const uint64_t difference = (ticks[1] - ticks[0]) & tick_mask;
        timer.gpu_time[slot->frame] += (uint64_t)((double)difference * nanoseconds_per_tick);
    }
    slot->is_full = false;
}

static void collect_all(void)
{
    if (device_of_app == VK_NULL_HANDLE || real_wait_idle == NULL || real_wait_idle(device_of_app) != VK_SUCCESS) {
        return;
    }
    for (uint32_t i = 0; i < SLOT_COUNT; i++) {
        if (slots[i].is_full) {
            read_slot(&slots[i], i);
        }
    }
}

static void start_queries(VkPhysicalDevice physical_device, uint32_t queue_family)
{
    enum { FAMILIES_MAX = 16 };
    VkQueueFamilyProperties families[FAMILIES_MAX];
    uint32_t count = FAMILIES_MAX;
    PFN_vkGetPhysicalDeviceQueueFamilyProperties get_families =
        (PFN_vkGetPhysicalDeviceQueueFamilyProperties)real_instance_function(
            instance_of_app, "vkGetPhysicalDeviceQueueFamilyProperties");
    PFN_vkGetPhysicalDeviceProperties get_properties = (PFN_vkGetPhysicalDeviceProperties)real_instance_function(
        instance_of_app, "vkGetPhysicalDeviceProperties");
    if (get_families == NULL || get_properties == NULL) {
        return;
    }
    get_families(physical_device, &count, families);
    const uint32_t bits = queue_family < count ? families[queue_family].timestampValidBits : 0U;
    if (bits == 0U) {
        return;
    }
    VkPhysicalDeviceProperties properties;
    get_properties(physical_device, &properties);
    nanoseconds_per_tick = (double)properties.limits.timestampPeriod;
    tick_mask = bits < 64U ? (UINT64_C(1) << bits) - 1U : UINT64_MAX;
    const VkQueryPoolCreateInfo info = {
        .sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO,
        .queryType = VK_QUERY_TYPE_TIMESTAMP,
        .queryCount = SLOT_COUNT * QUERIES_IN_SLOT,
    };
    timer.has_gpu_time = create_queries(device_of_app, &info, NULL, &queries) == VK_SUCCESS;
}

/* --- Device --- */

static bool find_query_functions(void)
{
    create_queries = (PFN_vkCreateQueryPool)real_device_function(device_of_app, "vkCreateQueryPool");
    destroy_queries = (PFN_vkDestroyQueryPool)real_device_function(device_of_app, "vkDestroyQueryPool");
    read_queries = (PFN_vkGetQueryPoolResults)real_device_function(device_of_app, "vkGetQueryPoolResults");
    reset_queries = (PFN_vkCmdResetQueryPool)real_device_function(device_of_app, "vkCmdResetQueryPool");
    write_timestamp = (PFN_vkCmdWriteTimestamp2)real_device_function(device_of_app, "vkCmdWriteTimestamp2");
    return create_queries != NULL && destroy_queries != NULL && read_queries != NULL && reset_queries != NULL &&
           write_timestamp != NULL;
}

static VKAPI_ATTR VkResult VKAPI_CALL create_device(VkPhysicalDevice physical_device, const VkDeviceCreateInfo *info,
                                                    const VkAllocationCallbacks *allocator, VkDevice *device)
{
    const VkResult result = real_create_device(physical_device, info, allocator, device);
    if (result != VK_SUCCESS) {
        return result;
    }
    keep_first(&timer.device_made);
    device_of_app = *device;
    timer.has_gpu_time = false;
    (void)memset(slots, 0, sizeof(slots));
    if (real_device_function == NULL) {
        real_device_function =
            (PFN_vkGetDeviceProcAddr)real_instance_function(instance_of_app, "vkGetDeviceProcAddr");
    }
    if (real_device_function != NULL && find_query_functions()) {
        start_queries(physical_device, info->pQueueCreateInfos[0].queueFamilyIndex); /* The app has one queue. */
    }
    return result;
}

static VKAPI_ATTR void VKAPI_CALL destroy_device(VkDevice device, const VkAllocationCallbacks *allocator)
{
    if (timer.has_gpu_time) {
        destroy_queries(device, queries, NULL);
        timer.has_gpu_time = false;
    }
    device_of_app = VK_NULL_HANDLE;
    real_destroy_device(device, allocator);
}

/* --- Pipelines --- */

static VKAPI_ATTR VkResult VKAPI_CALL create_shader(VkDevice device, const VkShaderModuleCreateInfo *info,
                                                    const VkAllocationCallbacks *allocator, VkShaderModule *shader)
{
    const uint64_t start = wall_now();
    const VkResult result = real_create_shader(device, info, allocator, shader);
    timer.pipeline_time += wall_now() - start;
    return result;
}

static VKAPI_ATTR VkResult VKAPI_CALL create_layout(VkDevice device, const VkPipelineLayoutCreateInfo *info,
                                                    const VkAllocationCallbacks *allocator, VkPipelineLayout *layout)
{
    const uint64_t start = wall_now();
    const VkResult result = real_create_layout(device, info, allocator, layout);
    timer.pipeline_time += wall_now() - start;
    return result;
}

static VKAPI_ATTR VkResult VKAPI_CALL create_pipelines(VkDevice device, VkPipelineCache cache, uint32_t count,
                                                       const VkGraphicsPipelineCreateInfo *infos,
                                                       const VkAllocationCallbacks *allocator, VkPipeline *pipelines)
{
    const uint64_t start = wall_now();
    const VkResult result = real_create_pipelines(device, cache, count, infos, allocator, pipelines);
    timer.pipeline_time += wall_now() - start;
    return result;
}

/* --- Commands --- */

static VKAPI_ATTR VkResult VKAPI_CALL begin_commands(VkCommandBuffer commands, const VkCommandBufferBeginInfo *info)
{
    const VkResult result = real_begin(commands, info);
    if (result != VK_SUCCESS || !timer.has_gpu_time) {
        return result;
    }
    const uint32_t index = next_slot;
    next_slot = (next_slot + 1U) % SLOT_COUNT;
    if (slots[index].is_full) {
        read_slot(&slots[index], index);
    }
    slots[index] = (slot_t){.commands = commands, .frame = timer.frame, .is_open = true};
    reset_queries(commands, queries, index * QUERIES_IN_SLOT, QUERIES_IN_SLOT);
    /* This stage waits for the commands before it. Thus the time of two frames does not overlap. */
    write_timestamp(commands, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, queries, index * QUERIES_IN_SLOT);
    return result;
}

static VKAPI_ATTR VkResult VKAPI_CALL end_commands(VkCommandBuffer commands)
{
    for (uint32_t i = 0; i < SLOT_COUNT; i++) {
        if (slots[i].is_open && slots[i].commands == commands) {
            write_timestamp(commands, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, queries, i * QUERIES_IN_SLOT + 1U);
            slots[i].is_open = false;
            slots[i].is_full = true;
        }
    }
    return real_end(commands);
}

static VKAPI_ATTR VkResult VKAPI_CALL submit(VkQueue queue, uint32_t count, const VkSubmitInfo2 *infos, VkFence fence)
{
    const uint64_t start = now();
    const VkResult result = real_submit(queue, count, infos, fence);
    timer.call_time += now() - start;
    return result;
}

static VKAPI_ATTR VkResult VKAPI_CALL wait_semaphores(VkDevice device, const VkSemaphoreWaitInfo *info, uint64_t limit)
{
    const uint64_t start = now();
    const VkResult result = real_wait_semaphores(device, info, limit);
    timer.call_time += now() - start;
    return result;
}

/* --- Window --- */

static VKAPI_ATTR VkResult VKAPI_CALL create_swapchain(VkDevice device, const VkSwapchainCreateInfoKHR *info,
                                                       const VkAllocationCallbacks *allocator, VkSwapchainKHR *swapchain)
{
    const VkResult result = real_create_swapchain(device, info, allocator, swapchain);
    if (result == VK_SUCCESS) {
        timer.has_window = true;
        timer.present_mode = info->presentMode;
    }
    return result;
}

static VKAPI_ATTR VkResult VKAPI_CALL acquire_image(VkDevice device, VkSwapchainKHR swapchain, uint64_t limit,
                                                    VkSemaphore semaphore, VkFence fence, uint32_t *index)
{
    const uint64_t start = now();
    const VkResult result = real_acquire(device, swapchain, limit, semaphore, fence, index);
    timer.call_time += now() - start;
    return result;
}

static VKAPI_ATTR VkResult VKAPI_CALL present_image(VkQueue queue, const VkPresentInfoKHR *info)
{
    keep_first(&timer.first_present);
    const uint64_t start = now();
    const VkResult result = real_present(queue, info);
    timer.call_time += now() - start;
    timer.presents += result >= VK_SUCCESS ? 1U : 0U;
    return result;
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
    {"vkCreateDevice", (PFN_vkVoidFunction)create_device, &real_create_device},
};

static const replacement_t device_replacements[] = {
    {"vkDestroyDevice", (PFN_vkVoidFunction)destroy_device, &real_destroy_device},
    {"vkDeviceWaitIdle", NULL, &real_wait_idle}, /* The library only needs the address. */
    {"vkBeginCommandBuffer", (PFN_vkVoidFunction)begin_commands, &real_begin},
    {"vkEndCommandBuffer", (PFN_vkVoidFunction)end_commands, &real_end},
    {"vkQueueSubmit2", (PFN_vkVoidFunction)submit, &real_submit},
    {"vkWaitSemaphores", (PFN_vkVoidFunction)wait_semaphores, &real_wait_semaphores},
    {"vkCreateSwapchainKHR", (PFN_vkVoidFunction)create_swapchain, &real_create_swapchain},
    {"vkAcquireNextImageKHR", (PFN_vkVoidFunction)acquire_image, &real_acquire},
    {"vkQueuePresentKHR", (PFN_vkVoidFunction)present_image, &real_present},
    {"vkCreateShaderModule", (PFN_vkVoidFunction)create_shader, &real_create_shader},
    {"vkCreatePipelineLayout", (PFN_vkVoidFunction)create_layout, &real_create_layout},
    {"vkCreateGraphicsPipelines", (PFN_vkVoidFunction)create_pipelines, &real_create_pipelines},
};

/* Keeps the address of the real function, and returns the function of this file if there is one. */
static PFN_vkVoidFunction replace(const replacement_t *entries, size_t count, const char *name, PFN_vkVoidFunction real)
{
    for (size_t i = 0; i < count && real != NULL; i++) {
        if (strcmp(entries[i].name, name) == 0) {
            (void)memcpy(entries[i].real, &real, sizeof(real));
            return entries[i].function != NULL ? entries[i].function : real;
        }
    }
    return real;
}

static VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL get_device_function(VkDevice device, const char *name)
{
    return replace(device_replacements, sizeof(device_replacements) / sizeof(device_replacements[0]), name,
                   real_device_function(device, name));
}

/* The two functions that the library exports */
VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance instance, const char *name);
vulkan_timer_t *benchmark_vulkan_timer(void);

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(VkInstance instance, const char *name)
{
    keep_first(&timer.first_call);
    if (real_instance_function == NULL) {
        real_instance_function = load_library();
    }
    if (real_instance_function == NULL) {
        return NULL;
    }
    instance_of_app = instance != VK_NULL_HANDLE ? instance : instance_of_app;
    return replace(instance_replacements, sizeof(instance_replacements) / sizeof(instance_replacements[0]), name,
                   real_instance_function(instance, name));
}

vulkan_timer_t *benchmark_vulkan_timer(void)
{
    return &timer;
}
