#include "system_user.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#ifndef PW_RENDERFULLCONTENT
#define PW_RENDERFULLCONTENT 0x00000002 /* MinGW does not have this value of Windows 8.1. */
#endif

static HWND window_of(SDL_Window *window)
{
    return (HWND)SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
}

/* The desktop window manager draws the content of the window. Other windows can cover it. */
bool system_user_sees(SDL_Window *window, system_pixel_t *pixels, size_t count)
{
    const HWND handle = window_of(window);
    RECT area = {0};
    if (GetClientRect(handle, &area) == 0) {
        return false;
    }
    const HDC screen = GetDC(NULL);
    const HDC memory = CreateCompatibleDC(screen);
    const HBITMAP bitmap = CreateCompatibleBitmap(screen, area.right, area.bottom);
    const HGDIOBJ old_bitmap = SelectObject(memory, bitmap);
    const BOOL drawn = PrintWindow(handle, memory, PW_CLIENTONLY | PW_RENDERFULLCONTENT);
    for (size_t i = 0; i < count; i++) {
        const COLORREF color = GetPixel(memory, pixels[i].x, pixels[i].y);
        pixels[i].color =
            (uint32_t)GetRValue(color) << 16U | (uint32_t)GetGValue(color) << 8U | (uint32_t)GetBValue(color);
    }
    (void)SelectObject(memory, old_bitmap);
    (void)DeleteObject(bitmap);
    (void)DeleteDC(memory);
    (void)ReleaseDC(NULL, screen);
    return drawn != 0;
}

/* These commands do not take the keyboard focus from the user. */
void system_user_minimize(SDL_Window *window)
{
    (void)ShowWindow(window_of(window), SW_SHOWMINNOACTIVE);
}

void system_user_restore(SDL_Window *window)
{
    (void)ShowWindow(window_of(window), SW_SHOWNOACTIVATE);
}

void system_user_stop(void)
{
}
