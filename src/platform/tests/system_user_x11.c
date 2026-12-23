#include "system_user.h"

#include <X11/Xlib.h>
#include <X11/Xutil.h>

static Display *display; /* a second connection to the X server */

static Window window_of(SDL_Window *window)
{
    if (display == NULL) {
        display = XOpenDisplay(NULL);
    }
    return (Window)SDL_GetNumberProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
}

bool system_user_sees(SDL_Window *window, system_pixel_t *pixels, size_t count)
{
    const Window x11_window = window_of(window);
    XWindowAttributes attributes;
    if (display == NULL || XGetWindowAttributes(display, x11_window, &attributes) == 0) {
        return false;
    }
    XImage *image = XGetImage(display, x11_window, 0, 0, (unsigned int)attributes.width,
                              (unsigned int)attributes.height, AllPlanes, ZPixmap);
    if (image == NULL) {
        return false;
    }
    for (size_t i = 0; i < count; i++) {
        const bool inside = pixels[i].x < attributes.width && pixels[i].y < attributes.height;
        pixels[i].color = inside ? (uint32_t)(XGetPixel(image, pixels[i].x, pixels[i].y) & 0xFFFFFFUL) : 0U;
    }
    (void)XDestroyImage(image);
    return true;
}

/* A window manager does the same when the user minimizes a window. Xvfb has no window manager. */
void system_user_minimize(SDL_Window *window)
{
    const Window x11_window = window_of(window);
    if (display != NULL) {
        (void)XUnmapWindow(display, x11_window);
        (void)XSync(display, False);
    }
}

void system_user_restore(SDL_Window *window)
{
    const Window x11_window = window_of(window);
    if (display != NULL) {
        (void)XMapWindow(display, x11_window);
        (void)XSync(display, False);
    }
}

void system_user_stop(void)
{
    if (display != NULL) {
        (void)XCloseDisplay(display);
        display = NULL;
    }
}
