#include <emp_internal/file.h>

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>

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
