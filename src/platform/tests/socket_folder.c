#include "socket_folder.h"

#include <empennage/testkit.h>

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_stdinc.h>

static SDL_EnumerationResult SDLCALL remove_file(void *data, const char *folder, const char *name)
{
    (void)data;
    char path[512];
    (void)SDL_snprintf(path, sizeof(path), "%s%s", folder, name);
    emp_check(SDL_RemovePath(path), "the test removes an old file");
    return SDL_ENUM_CONTINUE;
}

const char *emp_test_empty_socket_folder(void)
{
    const char *folder = SDL_getenv("EMP_MCP_FOLDER");
    emp_check(folder != NULL, "the test has a folder for its sockets");
    if (folder == NULL) {
        return "";
    }
    if (SDL_GetPathInfo(folder, NULL)) {
        emp_check(SDL_EnumerateDirectory(folder, remove_file, NULL) && SDL_RemovePath(folder), "the test removes the folder");
    }
    return folder;
}
