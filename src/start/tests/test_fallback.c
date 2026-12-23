/* EMP_RENDERER_AUTO uses the software renderer if Vulkan does not start. The Vulkan library for tests acts as a system without
 * a usable GPU. */

#include "../../platform/tests/vulkan_spy.h"

#include <emp_internal/platform.h>
#include <emp_internal/render_driver.h>
#include <emp_internal/vulkan_surface.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#include <stdlib.h>

typedef struct messages {
    unsigned int errors;
    unsigned int warnings;
    bool has_reason; /* A warning contains the reason of the test. */
    const char *reason;
} messages_t;

static messages_t messages;

static void check_message(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    messages.errors += level == EMP_LOG_ERROR ? 1U : 0U;
    if (level == EMP_LOG_WARNING) {
        messages.warnings++;
        messages.has_reason = messages.reason != NULL && SDL_strstr(message, messages.reason) != NULL;
    }
    if (SDL_strncmp(message, EMP_VALIDATION_PREFIX, sizeof(EMP_VALIDATION_PREFIX) - 1U) == 0) {
        emp_check(false, message);
    }
}

/* Starts a windowless app. The testkit always selects a renderer, thus this test does not use emp_test_start. */
static emp_result_t start(emp_renderer_t renderer)
{
    messages = (messages_t){.reason = messages.reason};
    emp_platform_set_windowless(true);
    const emp_result_t result = emp_start(&(emp_config_t){.renderer = renderer, .vulkan_validation = true});
    if (result != EMP_OK) {
        emp_platform_set_windowless(false);
    }
    return result;
}

static emp_renderer_t active_renderer(void)
{
    emp_renderer_info_t info = {0};
    emp_check(emp_renderer_info(&info) == EMP_OK, "the app can ask for the renderer");
    return info.renderer;
}

/* Vulkan cannot start now. */
static void check_no_vulkan(const vulkan_spy_t *spy, const char *reason, const char *description)
{
    SDL_Log("%s", description);
    messages.reason = reason;
    emp_check(start(EMP_RENDERER_AUTO) == EMP_OK, description);
    emp_check(active_renderer() == EMP_RENDERER_SOFTWARE, "the software renderer replaces Vulkan");
    emp_check(messages.warnings == 1U && messages.has_reason, "the log contains one warning with the reason");
    emp_check(messages.errors == 0U, "the app continues, thus the log contains no error");
    emp_check(spy == NULL || (spy->open_instances == 0U && spy->open_devices == 0U), "no Vulkan object is left");
    emp_window_t *window = NULL;
    emp_check(emp_window_open(NULL, &window) == EMP_OK, "a window opens");
    emp_check(emp_stop() == EMP_OK, "the app stops");

    emp_check(start(EMP_RENDERER_VULKAN) != EMP_OK, "an app can select an error instead of the software renderer");
    emp_check(messages.warnings == 0U && messages.errors > 0U, "the log contains the reason as an error");
    emp_check(!lv_is_initialized(), "nothing runs after the error");
}

static void check_vulkan(const vulkan_spy_t *spy, emp_renderer_t renderer, const char *description)
{
    messages.reason = NULL;
    emp_check(start(renderer) == EMP_OK && active_renderer() == EMP_RENDERER_VULKAN, description);
    emp_check(messages.warnings == 0U && spy->open_devices == 1U, "Vulkan starts without a warning");
    emp_check(emp_stop() == EMP_OK, "the app stops");
    emp_check(spy->open_instances == 0U && spy->open_devices == 0U, "no Vulkan object is left");
}

/* --- Systems --- */

static void check_failed_functions(vulkan_spy_t *spy)
{
    static const struct {
        const char *function;
        VkResult result;
        const char *reason;
    } failures[] = {
        {"vkCreateInstance", VK_ERROR_INCOMPATIBLE_DRIVER, "no GPU with Vulkan 1.3"},
        {"vkCreateInstance", VK_ERROR_INITIALIZATION_FAILED, "GPU error"},
        {"vkEnumeratePhysicalDevices", VK_ERROR_INITIALIZATION_FAILED, "GPU error"},
        {"vkCreateDevice", VK_ERROR_FEATURE_NOT_PRESENT, "GPU error"},
        {"vkCreateDevice", VK_ERROR_DEVICE_LOST, "GPU driver reset"},
        {"vkCreateSemaphore", VK_ERROR_OUT_OF_DEVICE_MEMORY, "out of memory"},
        {"vkCreateGraphicsPipelines", VK_ERROR_OUT_OF_DEVICE_MEMORY, "out of memory"},
    };
    static const VkPhysicalDeviceType gpu = VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU;
    spy->device_type = &gpu; /* CI has only a driver that draws with the CPU, and EMP_RENDERER_AUTO does not start it. */
    for (size_t i = 0; i < sizeof(failures) / sizeof(failures[0]); i++) {
        spy->failing_function = failures[i].function;
        spy->failure = (vulkan_spy_fault_t){failures[i].result, UINT32_MAX};
        check_no_vulkan(spy, failures[i].reason, failures[i].function);
    }
    spy->failing_function = NULL;
    spy->device_type = NULL;
}

static void check_devices(vulkan_spy_t *spy)
{
    spy->old_instance = true;
    check_no_vulkan(spy, "no GPU with Vulkan 1.3", "the Vulkan library is too old");
    spy->old_instance = false;
    spy->no_devices = true;
    check_no_vulkan(spy, "no GPU with Vulkan 1.3", "the system has no device");
    spy->no_devices = false;
    spy->no_graphics = true;
    check_no_vulkan(spy, "no GPU with Vulkan 1.3", "the device cannot draw");
    spy->no_graphics = false;
}

/* The software renderer of LVGL is faster than a Vulkan driver that draws with the CPU. */
static void check_device_types(vulkan_spy_t *spy)
{
    static const VkPhysicalDeviceType types[] = {VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU,
                                                 VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU,
                                                 VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU,
                                                 VK_PHYSICAL_DEVICE_TYPE_OTHER};
    static const VkPhysicalDeviceType cpu = VK_PHYSICAL_DEVICE_TYPE_CPU;
    for (size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
        spy->device_type = &types[i];
        check_vulkan(spy, EMP_RENDERER_AUTO, "Vulkan draws with each type of GPU");
    }
    spy->device_type = &types[0];
    spy->cpu_device_first = true;
    check_vulkan(spy, EMP_RENDERER_AUTO, "the app selects the GPU and not the device that draws with the CPU");
    check_vulkan(spy, EMP_RENDERER_VULKAN, "EMP_RENDERER_VULKAN also prefers the GPU");
    spy->cpu_device_first = false;

    spy->device_type = &cpu;
    check_no_vulkan(spy, "no GPU with Vulkan 1.3", "a device that draws with the CPU is not a GPU");
    emp_check(start(EMP_RENDERER_VULKAN) == EMP_ERROR_NO_VULKAN, "EMP_RENDERER_VULKAN does not hide a slow device");
    emp_vulkan_accept_cpu(true);
    check_vulkan(spy, EMP_RENDERER_VULKAN, "a test can use a device that draws with the CPU");
    emp_check(start(EMP_RENDERER_AUTO) == EMP_OK && active_renderer() == EMP_RENDERER_SOFTWARE,
              "EMP_RENDERER_AUTO does not use it in a test either");
    emp_check(emp_stop() == EMP_OK, "the app stops");
    emp_vulkan_accept_cpu(false);
    spy->device_type = NULL;
}

int main(void)
{
    emp_log_set(check_message, NULL);
    /* This is the first case, because the library stays loaded until the end of the program. */
    emp_check(SDL_SetHint(SDL_HINT_VULKAN_LIBRARY, "a_library_that_does_not_exist"), "SDL3 accepts the hint");
    check_no_vulkan(NULL, "no GPU with Vulkan 1.3", "the system has no Vulkan library");

    const char *path = getenv("EMP_TEST_VULKAN_SPY");
    SDL_SharedObject *library = path != NULL ? SDL_LoadObject(path) : NULL;
    const vulkan_spy_fn_t get_spy =
        library != NULL ? (vulkan_spy_fn_t)SDL_LoadFunction(library, "emp_test_vulkan_spy") : NULL;
    emp_check(get_spy != NULL && SDL_SetHint(SDL_HINT_VULKAN_LIBRARY, path), "the Vulkan library for tests loads");
    if (get_spy != NULL) {
        vulkan_spy_t *spy = get_spy();
        check_failed_functions(spy);
        check_devices(spy);
        check_device_types(spy);
    }
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
