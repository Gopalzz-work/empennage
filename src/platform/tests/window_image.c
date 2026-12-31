#include "window_image.h"

#include <emp_internal/platform.h>
#include <empennage/testkit.h>

#include <SDL3/SDL.h>

/* The caller ends the use with release_image. On Wayland, SDL_GetWindowSurface does not have the image of the renderer. */
static SDL_Surface *get_image(const emp_window_t *window, SDL_Window *system_window)
{
    if (SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") != 0) {
        return SDL_GetWindowSurface(system_window);
    }
    int32_t width = 0;
    int32_t height = 0;
    uint8_t *pixels = emp_wayland_shown_image(window, &width, &height);
    return pixels != NULL ? SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_XRGB8888, pixels, width * 4) : NULL;
}

static void release_image(SDL_Surface *image)
{
    if (SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0) {
        SDL_DestroySurface(image);
    }
}

bool emp_test_window_shows(const emp_window_t *window, SDL_Window *system_window, int x, int y, uint32_t color)
{
    SDL_Surface *image = get_image(window, system_window);
    Uint8 red = 0;
    Uint8 green = 0;
    Uint8 blue = 0;
    const bool valid = image != NULL && SDL_ReadSurfacePixel(image, x, y, &red, &green, &blue, NULL);
    release_image(image);
    return valid && ((uint32_t)red << 16U | (uint32_t)green << 8U | blue) == color;
}

void emp_test_damage_window(const emp_window_t *window, SDL_Window *system_window)
{
    SDL_Surface *image = get_image(window, system_window);
    emp_check(image != NULL && SDL_FillSurfaceRect(image, NULL, 0), "the image is damaged");
    release_image(image);
}
