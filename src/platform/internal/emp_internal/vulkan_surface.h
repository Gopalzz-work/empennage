/* The connection between Vulkan and the windows. Only the platform module calls SDL3. */

#ifndef EMP_INTERNAL_VULKAN_SURFACE_H
#define EMP_INTERNAL_VULKAN_SURFACE_H

#include <empennage/core.h>
#include <empennage/window.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

/* The handle types of Vulkan on a 64-bit system. The platform module does not include the Vulkan headers. */
struct VkInstance_T;
struct VkPhysicalDevice_T;
struct VkSurfaceKHR_T;

typedef void (*emp_vulkan_fn_t)(void);

/* Loads the Vulkan library of the system and writes the address of vkGetInstanceProcAddr. It also works in windowless
 * mode. The library stays loaded until the program ends. Thus a change of SDL_HINT_VULKAN_LIBRARY after the first
 * start has no effect. Returns EMP_ERROR_NO_VULKAN if the system has no Vulkan library. */
emp_result_t emp_vulkan_load(emp_vulkan_fn_t *get_instance_proc_addr);

/* For tests: EMP_RENDERER_VULKAN also accepts a Vulkan driver that draws with the CPU, because the computers of CI have no GPU.
 * EMP_RENDERER_AUTO never accepts one. The value stays until the next call. The testkit calls it. */
void emp_vulkan_accept_cpu(bool accept);
bool emp_vulkan_accepts_cpu(void);

/* Writes the names of the instance extensions that a window needs. They stay valid until emp_stop. In windowless mode, count
 * is 0. Returns EMP_ERROR_NO_VULKAN if the window system cannot show Vulkan images. The log contains the reason. */
emp_result_t emp_vulkan_window_extensions(const char *const **names, uint32_t *count);

/* Returns true if the queue family can show images in a window of this system. In windowless mode, it returns true. */
bool emp_vulkan_can_present(struct VkInstance_T *instance, struct VkPhysicalDevice_T *device, uint32_t queue_family);

/* Makes the surface of a window. The caller destroys it before the window closes. */
emp_result_t emp_window_create_surface(emp_window_t *window, struct VkInstance_T *instance,
                                       struct VkSurfaceKHR_T **surface);

/* Writes the size of the window content in display pixels. A window that the user cannot see has the size 0 x 0: it is
 * minimized, or the system reports it as hidden. After the user can see it again, the app draws the full window. */
void emp_window_pixel_size(const emp_window_t *window, uint32_t *width, uint32_t *height);

/* Returns the mode of the window description. The renderer can call it while the window opens. */
emp_present_mode_t emp_window_present_mode(const emp_window_t *window);

/* Returns the pixel order for the text of a display: EMP_SUBPIXEL_RGB, EMP_SUBPIXEL_BGR, or EMP_SUBPIXEL_OFF for grayscale
 * text. The app can select it in emp_config_t. Otherwise it is the order of the monitor that shows the window.
 * A renderer reads it at the start of each frame. If the value changes, the platform module marks the full display as
 * changed. */
emp_subpixel_t emp_display_pixel_order(const lv_display_t *display);

#endif
