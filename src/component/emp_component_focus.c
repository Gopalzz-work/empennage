/* The focus group of the window: the widgets that Tab reaches. */

#include "component_private.h"

#include <emp_internal/input.h>

/* A click does not scroll: the widget would move away below the mouse, and the click would not end on it. */
static void show_focused_widget(lv_event_t *event)
{
    lv_obj_t *widget = lv_event_get_current_target_obj(event);
    if (lv_obj_has_state(widget, LV_STATE_FOCUS_KEY)) {
        lv_obj_scroll_to_view_recursive(widget, LV_ANIM_OFF);
    }
}

emp_result_t emp_component_join_focus(lv_obj_t *widget)
{
    if (lv_obj_add_event_cb(widget, show_focused_widget, LV_EVENT_FOCUSED, NULL) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_group_t *group = emp_display_focus_group(lv_obj_get_display(widget));
    if (group == NULL) {
        return EMP_OK; /* The app made the display with LVGL. It has no keyboard of Empennage. */
    }
    lv_group_add_obj(group, widget);
    return lv_obj_get_group(widget) == group ? EMP_OK : EMP_ERROR_OUT_OF_MEMORY;
}
