#include <emp_internal/file.h>

#include <emp_internal/memory.h>

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>

#include <stdio.h>
#include <string.h>

emp_file_state_t emp_file_state(const char *path)
{
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE) {
        return (emp_file_state_t){0};
    }
    return (emp_file_state_t){
        .exists = true, .size = info.size, .modify_time = info.modify_time, .create_time = info.create_time};
}

emp_result_t emp_file_read(const char *path, char *buffer, size_t capacity, size_t *length)
{
    *length = 0;
    SDL_IOStream *stream = SDL_IOFromFile(path, "rb");
    if (stream == NULL) {
        return EMP_ERROR_FILE;
    }
    size_t used = 0;
    size_t size = 1;
    while (used < capacity && size > 0U) {
        size = SDL_ReadIO(stream, buffer + used, capacity - used);
        used += size;
    }
    /* A full buffer can be the full file. */
    char next = '\0';
    const bool is_larger = used == capacity && SDL_ReadIO(stream, &next, 1) == 1U;
    const bool is_read = is_larger || SDL_GetIOStatus(stream) == SDL_IO_STATUS_EOF;
    const bool is_closed = SDL_CloseIO(stream);
    if (is_larger) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    if (!is_read || !is_closed) {
        return EMP_ERROR_FILE;
    }
    *length = used;
    return EMP_OK;
}

static bool write_file(const char *path, const void *data, size_t size)
{
    SDL_IOStream *stream = SDL_IOFromFile(path, "wb");
    if (stream == NULL) {
        return false;
    }
    /* Without the flush, a power failure can leave the new name with an empty file. */
    const bool is_written = SDL_WriteIO(stream, data, size) == size && SDL_FlushIO(stream);
    const bool is_closed = SDL_CloseIO(stream);
    if (!is_written || !is_closed) {
        (void)SDL_RemovePath(path);
        return false;
    }
    return true;
}

emp_result_t emp_file_replace(const char *path, const void *data, size_t size)
{
    static const char ending[] = ".tmp";
    const size_t capacity = strlen(path) + sizeof(ending);
    char *temporary = emp_alloc(capacity);
    if (temporary == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    (void)snprintf(temporary, capacity, "%s%s", path, ending);
    emp_result_t result = EMP_ERROR_FILE;
    if (write_file(temporary, data, size)) {
        if (SDL_RenamePath(temporary, path)) {
            result = EMP_OK;
        } else {
            (void)SDL_RemovePath(temporary);
        }
    }
    emp_free(temporary);
    return result;
}
