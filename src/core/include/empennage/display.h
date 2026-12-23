/* Logical pixels and the display scale. */

#ifndef EMPENNAGE_DISPLAY_H
#define EMPENNAGE_DISPLAY_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Empennage uses logical pixels, but the lv_ functions use the pixels of the display.
 * Returns the number of display pixels for one logical pixel, for example 1.5. For a display that has no scale, it
 * returns 1. On a different thread than the UI thread, it also returns 1. The value changes when the user moves a window to a different monitor. LVGL then sends
 * LV_EVENT_RESOLUTION_CHANGED to the display. */
float emp_display_scale(const lv_display_t *display);

#ifdef __cplusplus
}
#endif

#endif
