/* A window of the system without a border, at a position, or above the other windows. */

#include "real_window.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>

#include <SDL3/SDL.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

static bool on_wayland(void)
{
    return SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0;
}

static emp_window_t *open_window(emp_window_desc_t desc)
{
    emp_window_t *window = NULL;
    desc.width = 320;
    desc.height = 240;
    emp_check(emp_window_open(&desc, &window) == EMP_OK, "a window opens");
    return window;
}

static void close_window(emp_window_t *window)
{
    emp_check(emp_window_close(window) == EMP_OK, "the window closes");
}

/* SDL3 only repeats the flag of the app. This function asks the system where the test can do it. */
static bool is_above_others(SDL_Window *system_window)
{
#if defined(_WIN32)
    HWND handle =
        SDL_GetPointerProperty(SDL_GetWindowProperties(system_window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    return (GetWindowLongPtrW(handle, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
#else
    return (SDL_GetWindowFlags(system_window) & SDL_WINDOW_ALWAYS_ON_TOP) != 0U;
#endif
}

static bool has_border(SDL_Window *system_window)
{
#if defined(_WIN32)
    int top = 0;
    return SDL_GetWindowBordersSize(system_window, &top, NULL, NULL, NULL) && top > 0;
#else
    return (SDL_GetWindowFlags(system_window) & SDL_WINDOW_BORDERLESS) == 0U;
#endif
}

static bool is_at(const emp_window_t *window, int32_t x, int32_t y)
{
    int system_x = 0;
    int system_y = 0;
    int32_t window_x = 0;
    int32_t window_y = 0;
    return SDL_GetWindowPosition(emp_test_system_window(), &system_x, &system_y) &&
           emp_window_position(window, &window_x, &window_y) == EMP_OK && window_x == system_x && window_y == system_y &&
           window_x == x && window_y == y;
}

/* X11 moves a window later. */
static bool comes_to(const emp_window_t *window, int32_t x, int32_t y)
{
    for (int i = 0; i < 40 && !is_at(window, x, y); i++) {
        emp_test_run_window(50);
    }
    return is_at(window, x, y);
}

static bool is_on_monitor(void)
{
    SDL_Rect area = {0};
    SDL_Rect monitor = {0};
    SDL_Window *system_window = emp_test_system_window();
    return SDL_GetWindowPosition(system_window, &area.x, &area.y) &&
           SDL_GetWindowSize(system_window, &area.w, &area.h) &&
           SDL_GetDisplayBounds(SDL_GetDisplayForWindow(system_window), &monitor) &&
           SDL_HasRectIntersection(&area, &monitor);
}

static void check_usual_window(void)
{
    emp_window_t *window = open_window((emp_window_desc_t){0});
    emp_check(has_border(emp_test_system_window()), "a window has a border");
    emp_check(!is_above_others(emp_test_system_window()), "a window is not above the others");
    close_window(window);
}

static void check_options(void)
{
    emp_window_t *window = open_window((emp_window_desc_t){.borderless = true, .always_on_top = true});
    emp_check(!has_border(emp_test_system_window()), "the window has no border");
    emp_check(on_wayland() || is_above_others(emp_test_system_window()), "the window is above the others");
    close_window(window);
}

static void check_position(void)
{
    SDL_Rect monitor = {0};
    emp_check(SDL_GetDisplayBounds(SDL_GetPrimaryDisplay(), &monitor), "the monitor has a position");
    const int32_t x = monitor.x + 120;
    const int32_t y = monitor.y + 90;
    emp_window_t *window =
        open_window((emp_window_desc_t){.borderless = true, .has_position = true, .x = x, .y = y});
    emp_check(comes_to(window, x, y), "the window opens at its position");
    emp_check(emp_window_set_position(window, x + 50, y + 30) == EMP_OK, "the app moves the window");
    emp_check(comes_to(window, x + 50, y + 30), "the window has the new position");
    close_window(window);

    window = open_window((emp_window_desc_t){.has_position = true, .x = 500000, .y = 500000});
    emp_test_run_window(100);
    emp_check(is_on_monitor(), "a window with a position on no monitor opens on a monitor");
    close_window(window);
}

static void check_wayland(void)
{
    int32_t x = 0;
    int32_t y = 0;
    emp_window_t *window = open_window((emp_window_desc_t){.has_position = true, .x = 120, .y = 90});
    emp_check(emp_window_set_position(window, 10, 10) == EMP_ERROR_NOT_SUPPORTED, "Wayland does not move a window");
    emp_check(emp_window_position(window, &x, &y) == EMP_ERROR_NOT_SUPPORTED, "Wayland does not tell the position");
    close_window(window);
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    emp_test_start_window_app();
    check_usual_window();
    check_options();
    if (on_wayland()) {
        check_wayland();
    } else {
        check_position();
    }
    emp_check(emp_stop() == EMP_OK, "the app stops");
    return emp_check_exit_code();
}
