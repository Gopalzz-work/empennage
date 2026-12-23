/* The rules for the keyboard focus. Only the sources of the platform module use these functions. */

#ifndef EMP_FOCUS_PRIVATE_H
#define EMP_FOCUS_PRIVATE_H

#include <lvgl.h>
#include <stdbool.h>

/* Returns true for a group of emp_focus_group_create. */
bool emp_focus_group_is_valid(const lv_group_t *group);

/* Call it before each key. If the widget with the focus is not visible any more, no widget has the focus after the
 * call. */
void emp_focus_before_key(lv_group_t *group);

/* LVGL moves the focus between these two calls. The group can be deleted then. */
void emp_focus_begin_move(lv_group_t *group);
void emp_focus_end_move(lv_group_t *group);

/* LVGL does not know that the widgets of other screens are not visible. Returns true if the focus is on one of them. */
bool emp_focus_must_move_on(const lv_group_t *group);

/* The window uses a different group: the widget of this group loses its focus state, and gets it again later. */
void emp_focus_leave(lv_group_t *group);
void emp_focus_enter(lv_group_t *group);

/* Does the work that is not possible while a widget handles an event: it releases the deleted groups and follows the new
 * widgets with the focus. emp_window_input must not call it, because a callback of a widget can send input. */
void emp_focus_end_callbacks(void);

#endif
