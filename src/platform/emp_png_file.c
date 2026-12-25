#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/png_file.h>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_properties.h>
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

/* Returns NULL if there is no memory. */
static SDL_Surface *make_surface(const uint8_t *pixels, int32_t width, int32_t height)
{
    SDL_Surface *surface = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32);
    const size_t row_size = (size_t)width * 4U;
    for (int32_t row = 0; surface != NULL && row < height; row++) {
        uint8_t *target = (uint8_t *)surface->pixels + (size_t)row * (size_t)surface->pitch;
        (void)memcpy(target, pixels + (size_t)row * row_size, row_size);
    }
    return surface;
}

emp_result_t emp_png_write(const char *path, const uint8_t *pixels, int32_t width, int32_t height)
{
    SDL_Surface *surface = make_surface(pixels, width, height);
    if (surface == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    const bool written = make_folder(path) && SDL_SavePNG(surface, path);
    SDL_DestroySurface(surface);
    if (!written) {
        emp_log(EMP_LOG_ERROR, "The system cannot write %s: %s", path, SDL_GetError());
        return EMP_ERROR_FILE;
    }
    return EMP_OK;
}

/* Replaces the surface with a smaller one if a side is too long. Returns false if there is no memory. */
static bool make_smaller(SDL_Surface **surface, int32_t side_max)
{
    const int longest = (*surface)->w > (*surface)->h ? (*surface)->w : (*surface)->h;
    if (longest <= side_max) {
        return true;
    }
    const int width = (int)((int64_t)(*surface)->w * side_max / longest);
    const int height = (int)((int64_t)(*surface)->h * side_max / longest);
    SDL_Surface *smaller = SDL_ScaleSurface(*surface, width > 0 ? width : 1, height > 0 ? height : 1,
                                            SDL_SCALEMODE_LINEAR);
    SDL_DestroySurface(*surface);
    *surface = smaller;
    return smaller != NULL;
}

/* Copies the content of the stream to a block of emp_alloc. */
static emp_result_t copy_stream(SDL_IOStream *stream, uint8_t **data, size_t *size)
{
    const void *content =
        SDL_GetPointerProperty(SDL_GetIOProperties(stream), SDL_PROP_IOSTREAM_DYNAMIC_MEMORY_POINTER, NULL);
    const Sint64 length = SDL_TellIO(stream);
    if (content == NULL || length <= 0) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    *data = emp_alloc((size_t)length);
    if (*data == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    (void)memcpy(*data, content, (size_t)length);
    *size = (size_t)length;
    return EMP_OK;
}

emp_result_t emp_png_encode(const uint8_t *pixels, int32_t *width, int32_t *height, int32_t side_max, uint8_t **data,
                            size_t *size)
{
    *data = NULL;
    *size = 0;
    SDL_Surface *surface = make_surface(pixels, *width, *height);
    SDL_IOStream *stream = SDL_IOFromDynamicMem();
    emp_result_t result = EMP_ERROR_OUT_OF_MEMORY;
    if (surface != NULL && stream != NULL && make_smaller(&surface, side_max) &&
        SDL_SavePNG_IO(surface, stream, false)) {
        *width = surface->w;
        *height = surface->h;
        result = copy_stream(stream, data, size);
    }
    SDL_DestroySurface(surface); /* NULL has no effect. */
    if (stream != NULL) {
        (void)SDL_CloseIO(stream);
    }
    return result;
}
