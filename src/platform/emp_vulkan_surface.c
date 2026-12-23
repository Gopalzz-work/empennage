#include <emp_internal/log.h>
#include <emp_internal/vulkan_surface.h>

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_loadso.h>
#include <stddef.h>

#ifdef _WIN32
static const char default_library[] = "vulkan-1.dll";
#else
static const char default_library[] = "libvulkan.so.1";
#endif

/* The program does not unload the library. The next emp_start uses it again. */
static SDL_SharedObject *vulkan_library;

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
            emp_log(EMP_LOG_ERROR, "The system cannot load the Vulkan library %s: %s", name, SDL_GetError());
            return EMP_ERROR_NO_VULKAN;
        }
    }
    *get_instance_proc_addr = SDL_LoadFunction(vulkan_library, "vkGetInstanceProcAddr");
    if (*get_instance_proc_addr == NULL) {
        emp_log(EMP_LOG_ERROR, "The Vulkan library is damaged: %s", SDL_GetError());
        return EMP_ERROR_NO_VULKAN;
    }
    return EMP_OK;
}

const char *const *emp_vulkan_window_extensions(uint32_t *count)
{
    *count = 0;
    return NULL;
}

bool emp_vulkan_can_present(struct VkInstance_T *instance, struct VkPhysicalDevice_T *device, uint32_t queue_family)
{
    (void)instance;
    (void)device;
    (void)queue_family;
    return false;
}

emp_result_t emp_window_create_surface(emp_window_t *window, struct VkInstance_T *instance,
                                       struct VkSurfaceKHR_T **surface)
{
    (void)window;
    (void)instance;
    *surface = NULL;
    return EMP_ERROR_NOT_SUPPORTED;
}
