/* The user drags the title bar or the edge of a window. Windows then runs its own event loop until the user releases the
 * mouse button, and the event functions of SDL3 do not return. */

#include "window_private.h"

#include <SDL3/SDL.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

void emp_sdl_end_drag(SDL_Window *system_window)
{
    HWND window =
        SDL_GetPointerProperty(SDL_GetWindowProperties(system_window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    if (window != NULL) {
        /* DefWindowProc then releases the mouse, and this ends the loop. The window keeps its size. If the message is
         * lost, the next frame of the drag sends it again. */
        (void)PostMessageW(window, WM_CANCELMODE, 0, 0);
    }
}

#else

void emp_sdl_end_drag(SDL_Window *system_window)
{
    (void)system_window; /* The other systems have no such loop. */
}

#endif
