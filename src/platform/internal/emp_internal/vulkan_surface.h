/* The connection between Vulkan and the windows. Only the platform module calls SDL3. */

#ifndef EMP_INTERNAL_VULKAN_SURFACE_H
#define EMP_INTERNAL_VULKAN_SURFACE_H

#include <empennage/core.h>
#include <empennage/window.h>
#include <stdbool.h>
#include <stdint.h>

/* The handle types of Vulkan on a 64-bit system. The platform module does not include the Vulkan headers. */
struct VkInstance_T;
struct VkPhysicalDevice_T;
struct VkSurfaceKHR_T;

typedef void (*emp_vulkan_fn_t)(void);

/* Loads the Vulkan library of the system and writes the address of vkGetInstanceProcAddr. It also works in windowless
 * mode. The library stays loaded until emp_stop. Returns EMP_ERROR_NO_VULKAN if the system has no Vulkan library. */
emp_result_t emp_vulkan_load(emp_vulkan_fn_t *get_instance_proc_addr);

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

/* Returns the pixel order of the monitor that shows the window: EMP_SUBPIXEL_RGB, EMP_SUBPIXEL_BGR, or EMP_SUBPIXEL_OFF
 * if it is not known. The value can change when LVGL sends LV_EVENT_RESOLUTION_CHANGED. */
emp_subpixel_t emp_window_pixel_order(const emp_window_t *window);

#endif
