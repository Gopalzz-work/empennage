/* The Vulkan renderer. It contains the LVGL draw unit. */

#ifndef EMP_INTERNAL_VULKAN_DRIVER_H
#define EMP_INTERNAL_VULKAN_DRIVER_H

#include <emp_internal/render_driver.h>

/* The start function also adds the draw unit to LVGL. The draw unit takes the draw tasks of all displays. */
extern const emp_render_driver_t emp_vulkan_driver;

#endif
