#include "vulkan_spy.h"

#include <empennage/testkit.h>

#include <SDL3/SDL.h>

#include <stdlib.h>

vulkan_spy_t *emp_test_open_vulkan_spy(void)
{
    const char *path = getenv("EMP_TEST_VULKAN_SPY");
    emp_check(path != NULL, "CTest gives the path of the Vulkan library for tests");
    SDL_SharedObject *library = path != NULL ? SDL_LoadObject(path) : NULL;
    const vulkan_spy_fn_t get_spy =
        library != NULL ? (vulkan_spy_fn_t)SDL_LoadFunction(library, "emp_test_vulkan_spy") : NULL;
    emp_check(get_spy != NULL && SDL_SetHint(SDL_HINT_VULKAN_LIBRARY, path), "the Vulkan library for tests loads");
    return get_spy != NULL ? get_spy() : NULL;
}
