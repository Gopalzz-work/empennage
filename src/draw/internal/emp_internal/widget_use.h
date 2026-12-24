/* Facts about a widget that LVGL has only in its private headers. Only the draw module can include these headers
 * (ADR-0003). emp_start gives the functions to the style module. */

#ifndef EMP_INTERNAL_WIDGET_USE_H
#define EMP_INTERNAL_WIDGET_USE_H

#include <lvgl.h>
#include <stdbool.h>

/* Returns true while a callback of this widget runs. */
bool emp_widget_runs_callback(const lv_obj_t *widget);

/* Returns true from the start of the deletion of this widget. */
bool emp_widget_is_deleting(const lv_obj_t *widget);

/* Returns true for a callback that is removed. LVGL keeps it in the list of the widget until the event ends. */
bool emp_callback_is_removed(const lv_event_dsc_t *callback);

/* Returns true if LVGL calls this callback for the event. */
bool emp_callback_gets(const lv_event_dsc_t *callback, lv_event_code_t code);

#endif
