/* The monitor of a window: its scale and its frequency. The user can move the window to a different monitor, or change the
 * settings of the monitor. */

#include "window_private.h"

#include <emp_internal/input.h>
#include <emp_internal/log.h>
#include <empennage/display.h>

#include <SDL3/SDL.h>

#include <math.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

/* --- Parts that depend on the system --- */

#if defined(_WIN32)

static HWND handle_of(SDL_Window *system_window)
{
    return SDL_GetPointerProperty(SDL_GetWindowProperties(system_window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
}

/* When a window moves to a different monitor, Windows changes the scale and the size at the same time. SDL3 changes its
 * scale later, when 80 % of the window is on the new monitor. Thus this code asks Windows. */
static float system_scale(SDL_Window *system_window)
{
    HWND window = handle_of(system_window);
    const UINT dpi = window != NULL ? GetDpiForWindow(window) : 0U;
    return dpi != 0U ? (float)dpi / (float)USER_DEFAULT_SCREEN_DPI : SDL_GetWindowDisplayScale(system_window);
}

/* The user put the window at an edge of the monitor, and Windows controls its size. */
static bool is_arranged(SDL_Window *system_window)
{
    typedef BOOL(WINAPI * is_arranged_fn_t)(HWND window);
    HMODULE library = GetModuleHandleW(L"user32.dll");
    HWND window = handle_of(system_window);
    if (library == NULL || window == NULL) {
        return false;
    }
    /* The function is not in the import library. Windows 10 has it since version 1903. */
    const is_arranged_fn_t function =
        (is_arranged_fn_t)(void (*)(void))GetProcAddress(library, "IsWindowArranged");
    return function != NULL && function(window) != 0;
}

/* Moves the window before its size changes, thus its center stays. If only its corner stays, a window between two monitors
 * can go back to the old monitor, get the old size, and so on without an end. The title bar stays on the monitor. */
static void keep_center(SDL_Window *system_window, int width_change, int height_change)
{
    int x = 0;
    int y = 0;
    int title_height = 0;
    SDL_Rect area = {0};
    if (!SDL_GetWindowPosition(system_window, &x, &y) ||
        !SDL_GetWindowBordersSize(system_window, &title_height, NULL, NULL, NULL) ||
        !SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(system_window), &area)) {
        return; /* The position is not important for the size. */
    }
    const int top = area.y + title_height;
    const int new_y = y - height_change / 2;
    (void)SDL_SetWindowPosition(system_window, x - width_change / 2, y >= top && new_y < top ? top : new_y);
}

#else

static float system_scale(SDL_Window *system_window)
{
    return SDL_GetWindowDisplayScale(system_window);
}

/* On X11 and Wayland, the window manager ignores a new size for such a window. */
static bool is_arranged(SDL_Window *system_window)
{
    (void)system_window;
    return false;
}

/* On X11 all monitors have one scale, and on Wayland the size does not change. */
static void keep_center(SDL_Window *system_window, int width_change, int height_change)
{
    (void)system_window;
    (void)width_change;
    (void)height_change;
}

#endif

/* --- Scale --- */

float emp_sdl_valid_scale(float scale)
{
    return scale >= 0.5f && scale <= 8.0f ? scale : 1.0f;
}

float emp_sdl_window_scale(SDL_Window *system_window)
{
    return emp_sdl_valid_scale(system_scale(system_window));
}

float emp_sdl_window_units(SDL_Window *system_window)
{
    return emp_sdl_valid_scale(emp_sdl_window_scale(system_window) / SDL_GetWindowPixelDensity(system_window));
}

bool emp_sdl_set_min_size(const emp_window_t *window)
{
    const float units = emp_sdl_window_units(window->system_window);
    const int width = window->min_width > 0 ? emp_to_display_pixels(window->min_width, units) : 0;
    const int height = window->min_height > 0 ? emp_to_display_pixels(window->min_height, units) : 0;
    return SDL_SetWindowMinimumSize(window->system_window, width, height);
}

/* Gives the window the size that it had in logical pixels before the scale changed. */
static bool restore_size(const emp_window_t *window)
{
    SDL_Window *system_window = window->system_window;
    const float units = emp_sdl_window_units(system_window);
    const int width = (int)roundf(window->floating.width * units);
    const int height = (int)roundf(window->floating.height * units);
    int old_width = 0;
    int old_height = 0;
    if (!emp_sdl_set_min_size(window) || !SDL_GetWindowSize(system_window, &old_width, &old_height)) {
        return false;
    }
    if (width == old_width && height == old_height) {
        return true;
    }
    keep_center(system_window, width - old_width, height - old_height);
    return SDL_SetWindowSize(system_window, width, height);
}

/* If only the rounding is different, the old length stays. Otherwise the window becomes smaller with each new scale. */
static void remember_length(float *length, int pixels, float scale)
{
    if (roundf(*length * scale) != (float)pixels) {
        *length = (float)pixels / scale;
    }
}

/* The size stays the same in logical pixels when the scale changes, but only if the system does not control the size. For
 * example, a maximized window fills its new monitor. When it is not maximized any more, it gets its old size. */
static void keep_logical_size(emp_window_t *window, float scale)
{
    SDL_Window *system_window = window->system_window;
    const SDL_WindowFlags controlled = SDL_WINDOW_MAXIMIZED | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MINIMIZED;
    if ((SDL_GetWindowFlags(system_window) & controlled) != 0U || is_arranged(system_window)) {
        return;
    }
    int width = 0;
    int height = 0;
    if (window->floating.scale != scale) {
        window->floating.scale = scale; /* A new size can call this code again. */
        if (!restore_size(window)) {
            emp_log(EMP_LOG_WARNING, "SDL3 could not keep the size of a window: %s", SDL_GetError());
        }
    } else if (SDL_GetWindowSizeInPixels(system_window, &width, &height) && width > 0 && height > 0) {
        remember_length(&window->floating.width, width, scale);
        remember_length(&window->floating.height, height, scale);
    }
}

void emp_sdl_follow_scale(emp_window_t *window)
{
    const float scale = emp_sdl_window_scale(window->system_window);
    if (scale != emp_display_scale(window->display)) {
        const emp_input_t input = {.kind = EMP_INPUT_SCALE, .scale = scale};
        const emp_result_t result = emp_window_input(window, &input);
        if (result != EMP_OK) {
            emp_log(EMP_LOG_WARNING, "A window ignored its new scale: %s.", emp_result_text(result));
        }
    }
    keep_logical_size(window, scale);
}

/* --- Frequency --- */

uint32_t emp_sdl_frame_period(SDL_Window *system_window)
{
    const float usual = 60.0f;
    const float lowest = 30.0f;
    const float highest = 240.0f; /* LVGL counts in milliseconds, and each frame uses CPU time. */
    const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(system_window));
    float frequency = mode != NULL && mode->refresh_rate > 0.0f ? mode->refresh_rate : usual;
    frequency = frequency < lowest ? lowest : (frequency > highest ? highest : frequency);
    return (uint32_t)(1000.0f / frequency); /* The shorter period loses no frame of the monitor. */
}
