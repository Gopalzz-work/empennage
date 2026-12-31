/* The overlay layer: widgets above the UI of one window, for example a dialog or an open list. */

#ifndef EMP_OVERLAY_PRIVATE_H
#define EMP_OVERLAY_PRIVATE_H

#include <empennage/core.h>
#include <lvgl.h>

/* An overlay is a widget in the top layer of a window. It fills the window, thus the UI below it gets no mouse and no
 * touch. It is above all older overlays of the window, and only the newest one gets input.
 * - Each overlay has its own focus group, thus Tab stays inside.
 * - An overlay belongs to its owner, a widget of the window. LVGL deletes the overlay together with its owner.
 *   If an event of the owner opens the overlay and also deletes the owner, the overlay closes after this event.
 * - To close an overlay, delete it with lv_obj_delete. The overlay or the UI below it gets the keyboard again, and the
 *   focus returns to the widget that had it. The app can delete the overlays of a window in each order.
 * - The top layer has no text style. Set the font, the size and the color of the text in the overlay. */

/* Makes an overlay without styles. A component can use this function as emp_component_type_t.create. Give the overlay a
 * style with .w = EMP_FULL and .h = EMP_FULL. It gets no keys until emp_overlay_open. Returns NULL if there is no
 * memory. */
lv_obj_t *emp_overlay_create(lv_obj_t *owner);

/* Call it before emp_overlay_open. While the overlay has the keyboard, it gets LV_EVENT_KEY for each new press of Enter,
 * after the widget with the focus and also if no widget has the focus. See emp_display_set_enter_widget. */
void emp_overlay_take_enter(lv_obj_t *overlay);

/* The last step, after all widgets in the overlay exist: the overlay gets the keyboard.
 * on_dismiss runs for Escape, and for a click on the overlay itself, thus beside its content. It is the last step of its
 * event, thus it can delete the overlay. A held Escape key dismisses only one overlay. NULL: the user cannot dismiss the
 * overlay. */
emp_result_t emp_overlay_open(lv_obj_t *overlay, void (*on_dismiss)(lv_obj_t *overlay, void *data), void *data);

/* Returns the overlay that contains the widget. An overlay contains itself. NULL: the widget is not in an overlay. */
lv_obj_t *emp_overlay_find(const lv_obj_t *widget);

/* Returns the focus group for the place of the widget in the widget tree: the group of its overlay or of its window. NULL:
 * the window has no keyboard of Empennage. */
lv_group_t *emp_overlay_focus_group(const lv_obj_t *widget);

#endif
