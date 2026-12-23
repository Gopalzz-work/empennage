#include "real_window.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#include <stdlib.h>

bool emp_test_has_monitor(void)
{
#if defined(__linux__)
    if (getenv("DISPLAY") == NULL && getenv("WAYLAND_DISPLAY") == NULL) {
        emp_check(getenv("CI") == NULL, "CI has a display. Run the tests with xvfb-run.");
        emp_check_skip("This computer has no X11 or Wayland display.");
        return false;
    }
#endif
    return true;
}

void emp_test_start_window_app(void)
{
    emp_check(SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0"), "SDL3 accepts the hint for the focus");
    emp_check(emp_start(&(emp_config_t){.renderer = EMP_RENDERER_SOFTWARE}) == EMP_OK, "the app starts");
    SDL_Log("The video driver of SDL3 is %s.", SDL_GetCurrentVideoDriver());
}

SDL_Window *emp_test_system_window(void)
{
    int count = 0;
    SDL_Window **windows = SDL_GetWindows(&count);
    SDL_Window *window = windows != NULL && count == 1 ? windows[0] : NULL;
    SDL_free(windows);
    return window;
}

static void end_run(lv_timer_t *timer)
{
    (void)timer;
    emp_check(emp_quit() == EMP_OK, "a callback can end emp_run");
}

void emp_test_run_window(uint32_t milliseconds)
{
    lv_timer_t *timer = lv_timer_create(end_run, milliseconds, NULL);
    lv_timer_set_repeat_count(timer, 1);
    emp_check(emp_run() == EMP_OK, "the app runs");
}
