/* The order of the red, green and blue parts of the pixels, and the font settings of the user. SDL3 does not know them.
 * docs/fonts.md lists what each system reports. */

#include "window_private.h"

#include <SDL3/SDL.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdio.h>
#include <wchar.h>

/* The values of PixelStructure in the registry */
enum { PIXELS_WITHOUT_ORDER = 0, PIXELS_RGB = 1, PIXELS_BGR = 2 };

/* The user turned on font smoothing and subpixel text for the full system. */
static bool has_subpixel_text(void)
{
    BOOL is_smooth = FALSE;
    UINT type = 0;
    return SystemParametersInfoW(SPI_GETFONTSMOOTHING, 0, &is_smooth, 0) && is_smooth &&
           SystemParametersInfoW(SPI_GETFONTSMOOTHINGTYPE, 0, &type, 0) && type == FE_FONTSMOOTHINGCLEARTYPE;
}

/* Reads a font setting of one monitor. The ClearType tool of Windows writes it for the user. device is the name that Windows
 * gives to the monitor, for example "\\\\.\\DISPLAY1". Returns false if the setting does not exist. */
static bool read_monitor_setting(const wchar_t *device, const wchar_t *name, DWORD *value)
{
    static const wchar_t prefix[] = L"\\\\.\\";
    const size_t prefix_length = sizeof(prefix) / sizeof(prefix[0]) - 1U;
    wchar_t path[96];
    if (wcsncmp(device, prefix, prefix_length) != 0 ||
        swprintf(path, sizeof(path) / sizeof(path[0]), L"Software\\Microsoft\\Avalon.Graphics\\%ls",
                 device + prefix_length) < 0) {
        return false;
    }
    DWORD size = sizeof(*value);
    if (RegGetValueW(HKEY_CURRENT_USER, path, name, RRF_RT_REG_DWORD, NULL, value, &size) == ERROR_SUCCESS) {
        return true;
    }
    size = sizeof(*value);
    return RegGetValueW(HKEY_LOCAL_MACHINE, path, name, RRF_RT_REG_DWORD, NULL, value, &size) == ERROR_SUCCESS;
}

static emp_subpixel_t system_order(SDL_Window *system_window, SDL_DisplayID monitor)
{
    (void)system_window;
    MONITORINFOEXW info = {.cbSize = sizeof(info)};
    HMONITOR handle = SDL_GetPointerProperty(SDL_GetDisplayProperties(monitor),
                                             SDL_PROP_DISPLAY_WINDOWS_HMONITOR_POINTER, NULL);
    if (handle == NULL || !GetMonitorInfoW(handle, (LPMONITORINFO)&info) || !has_subpixel_text()) {
        return EMP_SUBPIXEL_OFF;
    }
    DWORD level = 0;
    if (read_monitor_setting(info.szDevice, L"ClearTypeLevel", &level) && level == 0U) {
        return EMP_SUBPIXEL_OFF;
    }
    DWORD pixels = PIXELS_WITHOUT_ORDER;
    if (!read_monitor_setting(info.szDevice, L"PixelStructure", &pixels)) {
        UINT orientation = 0;
        if (!SystemParametersInfoW(SPI_GETFONTSMOOTHINGORIENTATION, 0, &orientation, 0)) {
            return EMP_SUBPIXEL_OFF;
        }
        pixels = orientation == FE_FONTSMOOTHINGORIENTATIONBGR ? PIXELS_BGR : PIXELS_RGB;
    }
    if (pixels == PIXELS_RGB) {
        return EMP_SUBPIXEL_RGB;
    }
    return pixels == PIXELS_BGR ? EMP_SUBPIXEL_BGR : EMP_SUBPIXEL_OFF;
}

#else

/* XGetDefault of Xlib. The first argument is the Display. */
typedef char *(*read_setting_fn_t)(void *connection, const char *program, const char *option);

/* Returns true for "0", "false", "no" and "off". The library Xft also looks only at the first letters. */
static bool is_off(const char *value)
{
    switch (value[0]) {
    case '0':
    case 'f':
    case 'F':
    case 'n':
    case 'N':
        return true;
    case 'o':
    case 'O':
        return value[1] == 'f' || value[1] == 'F';
    default:
        return false;
    }
}

/* On X11, the settings of the user are X resources. The desktop writes them. Wayland reports the order of a monitor, but
 * not if the user turned off subpixel text, thus the order counts as not known. */
static emp_subpixel_t system_order(SDL_Window *system_window, SDL_DisplayID monitor)
{
    /* On X11, SDL3 does not know if a monitor is turned. A monitor that is higher than wide is almost always a turned one. */
    const SDL_DisplayMode *mode = SDL_GetCurrentDisplayMode(monitor);
    if (mode == NULL || mode->h > mode->w) {
        return EMP_SUBPIXEL_OFF;
    }
    void *connection = SDL_GetPointerProperty(SDL_GetWindowProperties(system_window),
                                              SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL);
    SDL_SharedObject *library = connection != NULL ? SDL_LoadObject("libX11.so.6") : NULL;
    if (library == NULL) {
        return EMP_SUBPIXEL_OFF;
    }
    const read_setting_fn_t read_setting = (read_setting_fn_t)SDL_LoadFunction(library, "XGetDefault");
    const char *smoothing = read_setting != NULL ? read_setting(connection, "Xft", "antialias") : NULL;
    const char *order = read_setting != NULL ? read_setting(connection, "Xft", "rgba") : NULL;
    emp_subpixel_t result = EMP_SUBPIXEL_OFF;
    if (order != NULL && (smoothing == NULL || !is_off(smoothing))) {
        result = SDL_strcmp(order, "rgb") == 0 ? EMP_SUBPIXEL_RGB : result;
        result = SDL_strcmp(order, "bgr") == 0 ? EMP_SUBPIXEL_BGR : result;
    }
    SDL_UnloadObject(library); /* SDL3 also uses the library, thus it stays in memory. */
    return result;
}

#endif

emp_subpixel_t emp_sdl_pixel_order(SDL_Window *system_window)
{
    const SDL_DisplayID monitor = SDL_GetDisplayForWindow(system_window);
    /* On a turned monitor, the three parts of a pixel have a different direction. */
    const bool is_upright = monitor != 0U && SDL_GetCurrentDisplayOrientation(monitor) ==
                                                 SDL_GetNaturalDisplayOrientation(monitor);
    return is_upright ? system_order(system_window, monitor) : EMP_SUBPIXEL_OFF;
}
