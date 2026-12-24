/* After a driver reset, each Vulkan function returns an error, one after the other. The next try repairs the renderer. */

#include "failing_app.h"

#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

static vulkan_spy_t *spy;

/* The first try keeps the Vulkan instance, thus only the later tries call these functions. */
static const failure_t instance_failures[] = {
    {"vkEnumerateInstanceVersion", VK_ERROR_OUT_OF_HOST_MEMORY},
    {"vkCreateInstance", VK_ERROR_INCOMPATIBLE_DRIVER},
    {"vkCreateDebugUtilsMessengerEXT", VK_ERROR_OUT_OF_HOST_MEMORY},
};

/* All functions that the first try calls */
static const failure_t restart_failures[] = {
    {"vkEnumeratePhysicalDevices", VK_ERROR_INITIALIZATION_FAILED},
    {"vkCreateDevice", VK_ERROR_DEVICE_LOST},
    {"vkCreateSemaphore", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateCommandPool", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkAllocateCommandBuffers", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateSampler", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateDescriptorSetLayout", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateDescriptorPool", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateShaderModule", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreatePipelineLayout", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateGraphicsPipelines", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateBuffer", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkAllocateMemory", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkMapMemory", VK_ERROR_MEMORY_MAP_FAILED},
    {"vkBindBufferMemory", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkDeviceWaitIdle", VK_ERROR_DEVICE_LOST},
    {"vkWaitSemaphores", VK_ERROR_DEVICE_LOST},
    /* The first frame after the restart calls these functions. */
    {"vkCreateImage", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkBindImageMemory", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateImageView", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkAllocateDescriptorSets", VK_ERROR_OUT_OF_POOL_MEMORY},
    {"vkResetCommandPool", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkBeginCommandBuffer", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkEndCommandBuffer", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkGetSemaphoreCounterValue", VK_ERROR_DEVICE_LOST},
};

/* skip is the number of calls before the error. Returns false if the renderer did not call the function so often. */
static bool check_restart_failure(const failure_t *failure, unsigned int skip)
{
    emp_check(emp_test_run(STABLE_TIME) == EMP_OK, "the app runs");
    spy->failing_function = failure->function;
    spy->failure = (vulkan_spy_fault_t){failure->result, 1};
    spy->failure_skip = skip;
    emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(500) == EMP_OK, "the app continues after two errors");
    const bool failed = spy->failure.count == 0U;
    spy->failing_function = NULL;
    spy->failure_skip = 0;
    if (!failing_app_shows_ui()) {
        SDL_Log("%s, call %u", failure->function, skip + 1U);
        emp_check(false, "the window shows the full UI after the errors");
    }
    return failed;
}

static void check_instance_failures(void)
{
    for (size_t i = 0; i < sizeof(instance_failures) / sizeof(instance_failures[0]); i++) {
        const failure_t *failure = &instance_failures[i];
        emp_check(emp_test_run(STABLE_TIME) == EMP_OK, "the app runs");
        failing_app_fail_first_try();
        spy->failing_function = failure->function;
        spy->failure = (vulkan_spy_fault_t){failure->result, 1};
        emp_check(emp_test_run(500) == EMP_OK && spy->failure.count == 0U && failing_app_shows_ui(), failure->function);
        spy->failing_function = NULL;
    }
}

/* Some programs add a Vulkan layer to each app, and such a layer can lose memory with each instance. */
static void check_kept_instance(void)
{
    emp_check(emp_test_run(STABLE_TIME) == EMP_OK, "the app runs");
    const unsigned int instances = spy->instances;
    emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(500) == EMP_OK && failing_app_shows_ui(),
              "the driver resets");
    emp_check(spy->instances == instances, "the first try keeps the Vulkan instance");
    emp_check(emp_test_run(STABLE_TIME) == EMP_OK, "the app runs");
    failing_app_fail_first_try();
    emp_check(emp_test_run(500) == EMP_OK && failing_app_shows_ui(), "the second try works");
    emp_check(spy->instances == instances + 1U, "the second try makes a new Vulkan instance");
}

static void check_restart_failures(void)
{
    enum { SKIP_MAX = 40 };
    for (size_t i = 0; i < sizeof(restart_failures) / sizeof(restart_failures[0]); i++) {
        /* Most functions make several objects. The error comes at call 1, 2, 5 and 17. */
        unsigned int skip = 0;
        while (skip < SKIP_MAX && check_restart_failure(&restart_failures[i], skip)) {
            skip = skip == 0U ? 1U : skip * 4U;
        }
        SDL_Log("%s: an error until call %u", restart_failures[i].function, skip);
        emp_check(skip > 0U, restart_failures[i].function);
    }
}

int main(void)
{
    spy = failing_app_start();
    if (spy != NULL) {
        check_restart_failures();
        check_instance_failures();
        check_kept_instance();
        failing_app_stop();
    }
    return emp_check_exit_code();
}
