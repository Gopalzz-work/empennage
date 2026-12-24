#include "reset_app.h"
#include "real_window.h"

#include <empennage/testkit.h>

#include <SDL3/SDL.h>

enum { REPAIR_TIME = 3000 /* milliseconds. The repair is usually shorter, but the validation layers are slow. */ };

static const uint32_t test_colors[] = {0xA855F7, 0x3B82F6, 0xF97316, 0x14B8A6, 0xEC4899};

bool reset_app_start(reset_app_t *app)
{
    *app = (reset_app_t){.spy = emp_test_start_vulkan_app()};
    if (app->spy == NULL) {
        return false;
    }
    emp_test_open_window(&app->first, "Empennage first", EMP_PRESENT_VSYNC);
    emp_test_open_window(&app->second, "Empennage second", EMP_PRESENT_LATEST);
    if (app->first.window == NULL || app->second.window == NULL) {
        return false;
    }
    /* An X server without a compositor does not keep the image of a window below a different window. */
    emp_check(SDL_SetWindowPosition(app->first.system_window, 100, 100) &&
                  SDL_SetWindowPosition(app->second.system_window, 600, 100),
              "the windows are side by side");
    emp_check(reset_app_shows_windows(app), "each window shows its UI");
    return true;
}

bool reset_app_start_again(reset_app_t *app)
{
    emp_test_stop_vulkan_app();
    return reset_app_start(app);
}

void reset_app_change(test_window_t *window)
{
    static unsigned int count;
    emp_test_set_color(window, (int)(count % TEST_BOX_COUNT), test_colors[count % 5U]);
    count++;
}

bool reset_app_shows_windows(const reset_app_t *app)
{
    return emp_test_shows(&app->first) && emp_test_shows(&app->second);
}

void reset_app_fail(reset_app_t *app, const char *function, VkResult result, unsigned int count)
{
    const vulkan_spy_fault_t fault = {result, count};
    if (SDL_strcmp(function, "vkAcquireNextImageKHR") == 0) {
        app->spy->acquire = fault;
    } else if (SDL_strcmp(function, "vkQueuePresentKHR") == 0) {
        app->spy->present = fault;
    } else if (SDL_strcmp(function, "vkQueueSubmit2") == 0) {
        app->spy->submit = fault;
    } else {
        app->spy->failing_function = function;
        app->spy->failure = fault;
    }
}

bool reset_app_has_failed(const reset_app_t *app)
{
    const vulkan_spy_t *spy = app->spy;
    return spy->acquire.count == 0U && spy->present.count == 0U && spy->submit.count == 0U && spy->failure.count == 0U;
}

bool reset_app_is_repaired(const reset_app_t *app, unsigned int old_devices)
{
    const uint64_t end = SDL_GetTicks() + REPAIR_TIME;
    while (app->spy->devices == old_devices && SDL_GetTicks() < end) {
        emp_test_run_window(20);
    }
    emp_test_run_window(SETTLE_TIME);
    return app->spy->devices == old_devices + 1U && app->spy->open_devices == 1U;
}
