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
    if (GetClientRect(handle, &area) == 0 || area.right <= 0 || area.bottom <= 0) {
        return false;
    }
    const BITMAPINFO info = {
        .bmiHeader = {.biSize = sizeof(info.bmiHeader),
                      .biWidth = area.right,
                      .biHeight = -area.bottom, /* The first row is at the top. */
                      .biPlanes = 1,
                      .biBitCount = 32,
                      .biCompression = BI_RGB},
    };
    void *data = NULL;
    const HDC memory = CreateCompatibleDC(NULL);
    const HBITMAP bitmap = CreateDIBSection(memory, &info, DIB_RGB_COLORS, &data, NULL, 0);
    if (bitmap == NULL) {
        (void)DeleteDC(memory);
        return false;
    }
    const HGDIOBJ old_bitmap = SelectObject(memory, bitmap);
    const BOOL drawn = PrintWindow(handle, memory, PW_CLIENTONLY | PW_RENDERFULLCONTENT);
    (void)GdiFlush();
    const uint32_t *colors = data; /* 0x00RRGGBB, without padding between the rows */
    for (size_t i = 0; i < count; i++) {
        const bool inside = pixels[i].x < area.right && pixels[i].y < area.bottom;
        pixels[i].color =
            inside ? colors[(size_t)pixels[i].y * (size_t)area.right + (size_t)pixels[i].x] & 0xFFFFFFU : 0U;
    }
    (void)SelectObject(memory, old_bitmap);
    (void)DeleteObject(bitmap);
    (void)DeleteDC(memory);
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
