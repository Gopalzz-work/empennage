/* The driver resets while the windows are idle, minimized, hidden or new, or while the user moves an edge. */

#include "cpu_time.h"
#include "real_window.h"
#include "reset_app.h"
#include "system_user.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

enum {
    CHECK_TIME = 2000,      /* milliseconds. An idle app asks the GPU after this time if it still works. */
    IDLE_TIME = 2200,       /* milliseconds. It contains one check. */
    IDLE_CPU_TIME_MAX = 50, /* milliseconds. Windows counts in units of 16 ms. */
    FAILING_TIME = 2000,    /* milliseconds */
    FAILING_CPU_TIME_MAX = FAILING_TIME / 2 /* Each try starts Vulkan with its validation layers. */
};

static reset_app_t app;

/* Runs the app and returns the CPU time in milliseconds. */
static uint64_t run_cpu_time(uint32_t milliseconds)
{
    const uint64_t start_time = emp_test_cpu_time();
    emp_test_run_window(milliseconds);
    return emp_test_cpu_time() - start_time;
}

/* --- Idle and minimized windows --- */

static void check_idle(void)
{
    emp_test_run_window(SETTLE_TIME);
    const unsigned int devices = app.spy->devices;
    const unsigned int submissions = app.spy->submissions;
    const uint64_t cpu_time = run_cpu_time(IDLE_TIME);
    SDL_Log("The idle app used %u ms of CPU time in %d ms.", (unsigned int)cpu_time, (int)IDLE_TIME);
    emp_check(cpu_time <= IDLE_CPU_TIME_MAX, "an idle app uses almost no CPU time");
    emp_check(app.spy->submissions == submissions, "an idle app submits nothing, also if it asks the GPU");
    reset_app_fail(&app, "vkGetSemaphoreCounterValue", VK_ERROR_DEVICE_LOST, 1);
    emp_test_run_window(CHECK_TIME);
    emp_check(reset_app_is_repaired(&app, devices) && reset_app_has_failed(&app), "an idle app finds the reset");
    emp_check(reset_app_shows_windows(&app), "the windows of an idle app show their UI again");
}

static void check_minimized(void)
{
    system_user_minimize(app.first.system_window);
    system_user_minimize(app.second.system_window);
    emp_test_run_window(CHECK_TIME + 500);
    reset_app_fail(&app, "vkGetSemaphoreCounterValue", VK_ERROR_DEVICE_LOST, 1);
    emp_test_run_window(CHECK_TIME + 500);
    emp_check(!reset_app_has_failed(&app), "an app without a visible window does not ask the GPU");
    app.spy->failure.count = 0;
    const unsigned int devices = app.spy->devices;
    reset_app_fail(&app, "vkQueueSubmit2", VK_ERROR_DEVICE_LOST, 1);
    reset_app_change(&app.first);
    reset_app_change(&app.second);
    emp_check(reset_app_is_repaired(&app, devices) && reset_app_has_failed(&app),
              "the driver resets while the windows are minimized");
    system_user_restore(app.first.system_window);
    system_user_restore(app.second.system_window);
    emp_test_run_window(SETTLE_TIME);
    emp_check(reset_app_shows_windows(&app), "the windows show their UI after the user restores them");
}

/* Some systems do not tell the app that a window is hidden. The tries to show an image and the repair do not disturb each
 * other. */
static void check_hidden(void)
{
    reset_app_fail(&app, "vkAcquireNextImageKHR", VK_TIMEOUT, UINT32_MAX);
    reset_app_change(&app.first);
    emp_test_run_window(SETTLE_TIME);
    const unsigned int devices = app.spy->devices;
    reset_app_fail(&app, "vkCreateDevice", VK_ERROR_DEVICE_LOST,
                   2); /* The next tries come while no window has a target. */
    reset_app_fail(&app, "vkQueueSubmit2", VK_ERROR_DEVICE_LOST, 1);
    reset_app_change(&app.first);
    emp_check(reset_app_is_repaired(&app, devices) && app.spy->submit.count == 0U && app.spy->failure.count == 0U,
              "a hidden window does not stop the repair");
    const unsigned int submissions = app.spy->submissions;
    emp_test_run_window(1000);
    emp_check(app.spy->submissions == submissions, "a hidden window submits nothing after the repair");
    app.spy->acquire.count = 0;
    emp_test_run_window(500);
    emp_check(emp_test_shows_now(&app.first) && emp_test_shows_now(&app.second),
              "the windows show their UI when they are visible again");
}

/* At the reset, Vulkan has an image for the second window, but the window still uses it. */
static void check_late_image(void)
{
    enum { PERIOD = 10000, WAIT_MAX = 20 * 1000 * 1000 /* nanoseconds. The windows wait one after the other. */ };
    /* The new size gives the second window the newest swapchain. */
    emp_check(emp_window_set_size(app.second.window, 330, 240) == EMP_OK && emp_test_has_size(&app.second, 330, 240) &&
                  emp_test_shows(&app.second),
              "the second window changes its size");
    app.spy->watch = (vulkan_spy_watch_t){.swapchain = app.spy->newest_swapchain, .period = PERIOD, .is_late = true};
    for (int i = 0; i < 3; i++) {
        reset_app_change(&app.second);
        emp_test_run_window(100);
    }
    emp_check(app.spy->watch.presents == 1U, "the second window waits for its image");
    const unsigned int devices = app.spy->devices;
    app.spy->fence_wait_limit = 0;
    reset_app_fail(&app, "vkQueueSubmit2", VK_ERROR_DEVICE_LOST, 1);
    reset_app_change(&app.first);
    emp_check(reset_app_is_repaired(&app, devices) && reset_app_has_failed(&app),
              "a late image does not stop the repair");
    emp_check(app.spy->fence_wait_limit <= (uint64_t)WAIT_MAX, "the app does not wait long for the late image");
    emp_check(reset_app_shows_windows(&app), "both windows show their UI after the repair");
    app.spy->watch = (vulkan_spy_watch_t){0};

    reset_app_change(&app.first);
    emp_test_run_window(SETTLE_TIME);
    emp_check(app.spy->wait_limit == 0U, "with two windows, a frame does not wait for an image");
    emp_check(emp_window_close(app.second.window) == EMP_OK, "the second window closes");
    reset_app_change(&app.first);
    emp_test_run_window(SETTLE_TIME);
    emp_check(app.spy->wait_limit > 0U && emp_test_shows(&app.first),
              "with one window, a frame waits for its image again");
}

/* --- Resets at other times --- */

/* While the user moves the edge of a window, the app draws inside of the event function of SDL3. */
static void check_drag(void)
{
    SDL_Event event = {
        .window = {.type = SDL_EVENT_WINDOW_EXPOSED, .windowID = SDL_GetWindowID(app.first.system_window), .data1 = 1},
    };
    const unsigned int devices = app.spy->devices;
    reset_app_fail(&app, "vkQueueSubmit2", VK_ERROR_DEVICE_LOST, 1);
    for (int i = 0; i < 5; i++) {
        reset_app_change(&app.first);
        emp_check(SDL_SetWindowSize(app.first.system_window, 330 + i * 10, 250) && SDL_PushEvent(&event),
                  "the user moves the edge");
        SDL_Delay(10);
    }
    emp_check(reset_app_is_repaired(&app, devices) && reset_app_has_failed(&app) && reset_app_shows_windows(&app),
              "the windows show their UI after a reset in a drag");
}

static void check_new_window(void)
{
    test_window_t window;
    const unsigned int devices = app.spy->devices;
    reset_app_fail(&app, "vkCreateDevice", VK_ERROR_DEVICE_LOST, 3);
    app.spy->submit = (vulkan_spy_fault_t){VK_ERROR_DEVICE_LOST, 1};
    reset_app_change(&app.first);
    emp_test_run_window(60); /* The first tries fail, and Vulkan does not run now. */
    emp_check(!reset_app_has_failed(&app), "Vulkan does not start");
    emp_test_open_window(&window, "Empennage third", EMP_PRESENT_VSYNC);
    emp_check(window.window != NULL, "the app opens a window during the repair");
    if (window.window != NULL) {
        emp_check(SDL_SetWindowPosition(window.system_window, 100, 450), "the window does not cover the others");
        emp_check(reset_app_is_repaired(&app, devices) && reset_app_has_failed(&app), "the repair is complete");
        emp_check(emp_test_shows(&window) && reset_app_shows_windows(&app),
                  "all windows show their UI after the repair");
        emp_check(emp_window_close(window.window) == EMP_OK, "the window closes");
    }
}

/* Vulkan does not start again. The user closes the windows. */
static void check_close(void)
{
    reset_app_fail(&app, "vkCreateDevice", VK_ERROR_DEVICE_LOST, UINT32_MAX);
    app.spy->submit = (vulkan_spy_fault_t){VK_ERROR_DEVICE_LOST, 1};
    reset_app_change(&app.first);
    const uint64_t cpu_time = run_cpu_time(FAILING_TIME);
    SDL_Log("The app used %u ms of CPU time in %d ms.", (unsigned int)cpu_time, (int)FAILING_TIME);
    emp_check(cpu_time <= FAILING_CPU_TIME_MAX, "the tries do not use all CPU time");
    emp_check(app.spy->open_devices == 0U, "Vulkan does not run");
    SDL_Event event = {
        .window = {.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED, .windowID = SDL_GetWindowID(app.first.system_window)}};
    emp_check(SDL_PushEvent(&event), "the user closes a window");
    event.window.windowID = SDL_GetWindowID(app.second.system_window);
    emp_check(SDL_PushEvent(&event), "the user closes the other window");
    const uint64_t start_time = SDL_GetTicks();
    emp_check(emp_run() == EMP_OK && SDL_GetTicks() - start_time < 500U, "emp_run ends without a delay");
}

/* The app stops before the repair. */
static void check_stop(void)
{
    reset_app_fail(&app, "vkQueueSubmit2", VK_ERROR_DEVICE_LOST, 1);
    reset_app_change(&app.first);
    lv_refr_now(app.first.display);
    emp_check(reset_app_has_failed(&app), "the driver resets before the stop");
}

int main(void)
{
    static void (*const checks[])(void) = {
        check_idle, check_minimized,  check_hidden, check_late_image,
        check_drag, check_new_window, check_close,  check_stop,
    };
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    for (size_t i = 0; i < sizeof(checks) / sizeof(checks[0]); i++) {
        if (reset_app_start(&app)) {
            checks[i]();
        }
        emp_test_stop_vulkan_app();
    }
    return emp_check_exit_code();
}
