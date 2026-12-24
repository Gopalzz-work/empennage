#include "window_private.h"

#include <emp_internal/log.h>
#include <emp_internal/vulkan_surface.h>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_loadso.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_vulkan.h>
#include <stddef.h>

#ifdef _WIN32
static const char default_library[] = "vulkan-1.dll";
#else
static const char default_library[] = "libvulkan.so.1";
#endif

/* The program does not unload the library. The next emp_start uses it again. */
static SDL_SharedObject *vulkan_library;

static bool accepts_cpu;

void emp_vulkan_accept_cpu(bool accept)
{
    accepts_cpu = accept;
}

bool emp_vulkan_accepts_cpu(void)
{
    return accepts_cpu;
}

emp_result_t emp_vulkan_load(emp_vulkan_fn_t *get_instance_proc_addr)
{
    *get_instance_proc_addr = NULL;
    if (vulkan_library == NULL) {
        /* SDL_Vulkan_LoadLibrary needs SDL video, which windowless mode does not start. For a window, SDL loads the
         * library that this hint names. The names must be equal. */
        const char *hint = SDL_GetHint(SDL_HINT_VULKAN_LIBRARY);
        const char *name = hint != NULL ? hint : default_library;
        vulkan_library = SDL_LoadObject(name);
        if (vulkan_library == NULL) {
            emp_log(emp_log_failure_level(), "The system cannot load the Vulkan library %s: %s", name, SDL_GetError());
            return EMP_ERROR_NO_VULKAN;
        }
    }
    *get_instance_proc_addr = SDL_LoadFunction(vulkan_library, "vkGetInstanceProcAddr");
    if (*get_instance_proc_addr == NULL) {
        emp_log(emp_log_failure_level(), "The Vulkan library is damaged: %s", SDL_GetError());
        return EMP_ERROR_NO_VULKAN;
    }
    return EMP_OK;
}

static bool is_windowless(void)
{
    const emp_window_system_t *system = emp_platform_window_system();
    return system == NULL || !system->visible;
}

emp_result_t emp_vulkan_window_extensions(const char *const **names, uint32_t *count)
{
    *names = NULL;
    *count = 0;
    if (is_windowless()) {
        return EMP_OK;
    }
    /* SDL3 needs its own reference to the library for all Vulkan functions. It releases the library at its stop. */
    if (!SDL_Vulkan_LoadLibrary(NULL)) {
        emp_log(emp_log_failure_level(), "The windows of this system cannot show Vulkan images: %s", SDL_GetError());
        return EMP_ERROR_NO_VULKAN;
    }
    *names = SDL_Vulkan_GetInstanceExtensions(count);
    return EMP_OK;
}

bool emp_vulkan_can_present(struct VkInstance_T *instance, struct VkPhysicalDevice_T *device, uint32_t queue_family)
{
    return is_windowless() || SDL_Vulkan_GetPresentationSupport(instance, device, queue_family);
}

emp_result_t emp_window_create_surface(emp_window_t *window, struct VkInstance_T *instance,
                                       struct VkSurfaceKHR_T **surface)
{
    *surface = NULL;
    if (!SDL_Vulkan_CreateSurface(window->system_window, instance, NULL, surface)) {
        emp_log(emp_log_failure_level(), "SDL3 could not connect Vulkan to a window: %s", SDL_GetError());
        return EMP_ERROR_SYSTEM;
    }
    return EMP_OK;
}

void emp_window_pixel_size(const emp_window_t *window, uint32_t *width, uint32_t *height)
{
    *width = 0;
    *height = 0;
    if (!emp_window_is_open(window)) {
        return;
    }
    if (window->system_window == NULL) { /* windowless mode */
        *width = (uint32_t)lv_display_get_horizontal_resolution(window->display);
        *height = (uint32_t)lv_display_get_vertical_resolution(window->display);
        return;
    }
    /* SDL3 returns the last size of a minimized window. */
    const SDL_WindowFlags invisible = SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_OCCLUDED;
    int system_width = 0;
    int system_height = 0;
    if ((SDL_GetWindowFlags(window->system_window) & invisible) == 0U &&
        SDL_GetWindowSizeInPixels(window->system_window, &system_width, &system_height) && system_width > 0 &&
        system_height > 0) {
        *width = (uint32_t)system_width;
        *height = (uint32_t)system_height;
    }
}
