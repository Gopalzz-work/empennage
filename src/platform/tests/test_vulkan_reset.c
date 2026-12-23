/* A Vulkan function for windows returns an error one time: the driver reset, or a window lost its Vulkan surface. The app
 * continues, and the user sees all windows again. */

#include "real_window.h"
#include "reset_app.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>

#include <SDL3/SDL.h>

static reset_app_t app;

typedef struct failure {
    const char *function;
    VkResult result;
    bool new_device;    /* The renderer starts Vulkan again. */
    bool new_swapchain; /* The function works only for a new swapchain. */
} failure_t;

static const failure_t failures[] = {
    {"vkAcquireNextImageKHR", VK_ERROR_SURFACE_LOST_KHR, false, false},
    {"vkQueuePresentKHR", VK_ERROR_SURFACE_LOST_KHR, false, false},
    {"vkGetPhysicalDeviceSurfaceCapabilitiesKHR", VK_ERROR_SURFACE_LOST_KHR, false, true},
    {"vkCreateSwapchainKHR", VK_ERROR_SURFACE_LOST_KHR, false, true},
    {"vkAcquireNextImageKHR", VK_ERROR_DEVICE_LOST, true, false},
    {"vkQueuePresentKHR", VK_ERROR_DEVICE_LOST, true, false},
    {"vkQueueSubmit2", VK_ERROR_DEVICE_LOST, true, false},
    {"vkCreateSwapchainKHR", VK_ERROR_DEVICE_LOST, true, true},
    {"vkCreateSwapchainKHR", VK_ERROR_NATIVE_WINDOW_IN_USE_KHR, true, true},
    {"vkCreateSwapchainKHR", VK_ERROR_OUT_OF_DEVICE_MEMORY, true, true},
    {"vkGetSwapchainImagesKHR", VK_ERROR_OUT_OF_DEVICE_MEMORY, true, true},
    {"vkGetPhysicalDeviceSurfaceCapabilitiesKHR", VK_ERROR_OUT_OF_DEVICE_MEMORY, true, true},
    {"vkWaitForFences", VK_ERROR_DEVICE_LOST, true, false},
    {"vkResetFences", VK_ERROR_OUT_OF_DEVICE_MEMORY, true, false},
    {"vkCreateFence", VK_ERROR_OUT_OF_HOST_MEMORY, true, true},
};

static void check_failure(const failure_t *failure)
{
    SDL_Log("%s returns the error %d.", failure->function, (int)failure->result);
    if (failure->new_device && !reset_app_start_again(&app)) {
        return;
    }
    emp_test_run_window(SETTLE_TIME);
    const unsigned int devices = app.spy->devices;
    const unsigned int surfaces = app.spy->surfaces;
    reset_app_fail(&app, failure->function, failure->result, 1);
    if (failure->new_swapchain) {
        static int width = 300;
        width = width == 300 ? 330 : 300;
        emp_check(emp_window_set_size(app.first.window, width, 240) == EMP_OK &&
                      emp_test_has_size(&app.first, width, 240),
                  "the window changes its size");
    }
    reset_app_change(&app.first);
    if (failure->new_device) {
        emp_check(reset_app_is_repaired(&app, devices), "an error of the device starts Vulkan again");
    } else {
        emp_test_run_window(SETTLE_TIME);
        emp_check(app.spy->devices == devices, "an error of the surface does not start Vulkan again");
    }
    emp_check(reset_app_has_failed(&app), "the function returns the error");
    emp_check(emp_test_shows_now(&app.first), "the window shows the change after the error");
    emp_check(reset_app_shows_windows(&app), "both windows show their UI after the error");
    emp_check(app.spy->surfaces == surfaces + (failure->new_device ? 2U : 1U),
              "only the windows that need a new surface get one");
    emp_check(app.spy->open_swapchains == 2U && app.spy->open_devices == 1U, "no old Vulkan object is left");
}

/* The new surface does not work either. */
static void check_repeated_loss(void)
{
    emp_test_run_window(SETTLE_TIME);
    const unsigned int devices = app.spy->devices;
    reset_app_fail(&app, "vkQueuePresentKHR", VK_ERROR_SURFACE_LOST_KHR, 2);
    reset_app_change(&app.first);
    emp_test_run_window(1000);
    emp_check(reset_app_has_failed(&app) && emp_test_shows_now(&app.first) && app.spy->devices == devices,
              "the window gets more than one new surface");
    reset_app_fail(&app, "vkAcquireNextImageKHR", VK_ERROR_SURFACE_LOST_KHR, 5);
    reset_app_change(&app.first);
    emp_check(reset_app_is_repaired(&app, devices) && reset_app_has_failed(&app) && emp_test_shows_now(&app.first),
              "after too many new surfaces, Vulkan starts again");
    reset_app_fail(&app, "vkCreateSurface", VK_ERROR_OUT_OF_HOST_MEMORY, 1);
    reset_app_fail(&app, "vkQueuePresentKHR", VK_ERROR_SURFACE_LOST_KHR, 1);
    reset_app_change(&app.first);
    emp_test_run_window(1000);
    emp_check(reset_app_has_failed(&app) && reset_app_shows_windows(&app),
              "the app continues if the system cannot make a surface");
}

/* The system never makes a new surface. */
static void check_endless_loss(void)
{
    emp_test_run_window(SETTLE_TIME);
    const unsigned int devices = app.spy->devices;
    const unsigned int errors = emp_test_log_count(EMP_LOG_ERROR);
    reset_app_fail(&app, "vkCreateSurface", VK_ERROR_OUT_OF_HOST_MEMORY, UINT32_MAX);
    reset_app_fail(&app, "vkQueuePresentKHR", VK_ERROR_SURFACE_LOST_KHR, 1);
    reset_app_change(&app.first);
    emp_test_run_window(2000);
    emp_check(app.spy->devices > devices, "Vulkan starts again if the system makes no surface");
    /* The first frame has three tries, and each repair has one try. In 2 seconds, there are 7 repairs or fewer. */
    emp_check(emp_test_log_count(EMP_LOG_ERROR) - errors <= 10U, "the number of tries and messages has a limit");
    app.spy->failing_function = NULL;
    emp_test_run_window(4000);
    emp_check(reset_app_shows_windows(&app), "the app continues when the system makes a surface again");
}

int main(void)
{
    if (!emp_test_has_monitor() || !reset_app_start(&app)) {
        return emp_check_exit_code();
    }
    for (size_t i = 0; i < sizeof(failures) / sizeof(failures[0]); i++) {
        check_failure(&failures[i]);
    }
    if (reset_app_start_again(&app)) {
        check_repeated_loss();
    }
    if (reset_app_start_again(&app)) {
        check_endless_loss();
    }
    emp_test_stop_vulkan_app();
    return emp_check_exit_code();
}
