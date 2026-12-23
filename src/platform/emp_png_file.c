#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/png_file.h>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_surface.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

enum { FOLDER_MAX = 1024 };

/* Copies the rows of an RGBA surface to a new block without padding. */
static emp_result_t copy_pixels(const SDL_Surface *surface, uint8_t **pixels)
{
    const size_t row_size = (size_t)surface->w * 4U;
    uint8_t *copy = emp_alloc(row_size * (size_t)surface->h);
    if (copy == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    for (int row = 0; row < surface->h; row++) {
        const uint8_t *source = (const uint8_t *)surface->pixels + (size_t)row * (size_t)surface->pitch;
        (void)memcpy(copy + (size_t)row * row_size, source, row_size);
    }
    *pixels = copy;
    return EMP_OK;
}

emp_result_t emp_png_read(const char *path, uint8_t **pixels, int32_t *width, int32_t *height)
{
    if (!SDL_GetPathInfo(path, NULL)) {
        return EMP_ERROR_FILE;
    }
    SDL_Surface *file_surface = SDL_LoadPNG(path);
    SDL_Surface *surface = file_surface != NULL ? SDL_ConvertSurface(file_surface, SDL_PIXELFORMAT_RGBA32) : NULL;
    SDL_DestroySurface(file_surface);
    if (surface == NULL) {
        emp_log(EMP_LOG_ERROR, "%s is not a correct PNG file: %s", path, SDL_GetError());
        return EMP_ERROR_BAD_FORMAT;
    }
    const emp_result_t result = copy_pixels(surface, pixels);
    *width = surface->w;
    *height = surface->h;
    SDL_DestroySurface(surface);
    return result;
}

/* Makes the folder of a file, and the folders above it. */
static bool make_folder(const char *path)
{
    const char *slash = strrchr(path, '/');
    if (slash == NULL) {
        return true;
    }
    char folder[FOLDER_MAX];
    const size_t length = (size_t)(slash - path);
    if (length >= sizeof(folder)) {
        return false;
    }
    (void)memcpy(folder, path, length);
    folder[length] = '\0';
    return SDL_CreateDirectory(folder);
}

emp_result_t emp_png_write(const char *path, const uint8_t *pixels, int32_t width, int32_t height)
{
    SDL_Surface *surface = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32);
    if (surface == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    const size_t row_size = (size_t)width * 4U;
    for (int32_t row = 0; row < height; row++) {
        uint8_t *target = (uint8_t *)surface->pixels + (size_t)row * (size_t)surface->pitch;
        (void)memcpy(target, pixels + (size_t)row * row_size, row_size);
    }
    const bool written = make_folder(path) && SDL_SavePNG(surface, path);
    SDL_DestroySurface(surface);
    if (!written) {
        emp_log(EMP_LOG_ERROR, "The system cannot write %s: %s", path, SDL_GetError());
        return EMP_ERROR_FILE;
    }
    return EMP_OK;
}
