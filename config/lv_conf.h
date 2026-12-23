/* The LVGL configuration of Empennage. An option that is not here has the LVGL default value. */

#ifndef LV_CONF_H
#define LV_CONF_H

/* Empennage needs this value. The core module connects LVGL to mimalloc. */
#define LV_USE_STDLIB_MALLOC LV_STDLIB_CUSTOM

/* The C library is faster than the LVGL functions on a desktop system. */
#define LV_USE_STDLIB_STRING LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB

#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_XRGB8888

#define LV_BUILD_EXAMPLES 0
#define LV_BUILD_DEMOS 0

#endif
