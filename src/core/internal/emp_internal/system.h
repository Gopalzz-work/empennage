/* Facts about the system. The platform module writes them, and the style and text modules read them. In a test, the
 * testkit writes the setting for reduced motion. */

#ifndef EMP_INTERNAL_SYSTEM_H
#define EMP_INTERNAL_SYSTEM_H

#include <empennage/core.h>
#include <empennage/display.h>
#include <stdbool.h>
#include <stdint.h>

/* Sets the value of emp_display_scale and the DPI of LVGL. Permitted values are 0.5 to 8.
 * The DPI is 160 * scale, because LV_DPX of LVGL returns its argument at 160. LVGL starts each display with LV_DPI_DEF,
 * thus the first call sets the DPI also for a scale of 1.
 * If the value changes, the display gets LV_EVENT_RESOLUTION_CHANGED. The same event reports a new size, thus a module
 * needs only this event to calculate its values again. */
emp_result_t emp_display_set_scale(lv_display_t *display, float scale);

/* The user asked the system for less motion. The platform sets the value before the style module starts. */
void emp_system_set_reduced_motion(bool reduced);

/* Returns false if the system has no such setting. */
bool emp_system_reduced_motion(void);

/* The time between two frames of the fastest open window, in milliseconds. 0: not known, for example in windowless
 * mode. The platform module writes it. */
void emp_system_set_frame_period(uint32_t milliseconds);
uint32_t emp_system_frame_period(void);

#endif
