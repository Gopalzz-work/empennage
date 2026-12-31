/* The LVGL configuration of Empennage. An option that is not here has the LVGL default value. */

#ifndef LV_CONF_H
#define LV_CONF_H

/* Empennage needs this value. The core module connects LVGL to mimalloc. */
#define LV_USE_STDLIB_MALLOC LV_STDLIB_CUSTOM

/* The C library is faster than the LVGL functions on a desktop system. */
#define LV_USE_STDLIB_STRING LV_STDLIB_CLIB
#define LV_USE_STDLIB_SPRINTF LV_STDLIB_CLIB

/* Points of lines and triangles, and angles of arcs, are floats. With integers, the tip of a slow needle moves in visible
 * steps. Only the Vulkan renderer uses the fractions. An app can select 0: see docs/build.md. */
#ifndef LV_USE_FLOAT
#define LV_USE_FLOAT 1
#endif

#define LV_COLOR_FORMAT_DEFAULT LV_COLOR_FORMAT_XRGB8888

/* bytes. LVGL draws a widget with opacity into a layer, and it divides a larger layer into strips. The Vulkan renderer
 * then needs one pass for each strip, and the software renderer draws the children of the widget again for each strip.
 * This value is sufficient for a window with 7680 x 4320 pixels. LVGL allocates only the size of the layer. */
#define LV_DRAW_LAYER_SIMPLE_BUF_SIZE (128 * 1024 * 1024)

#define LV_BUILD_EXAMPLES 0
#define LV_BUILD_DEMOS 0

#endif
