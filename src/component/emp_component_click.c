/* Clicks. LVGL sends LV_EVENT_CLICKED for the mouse, a touch and Enter, but not for Space. */

#include "component_private.h"

#include <empennage/key.h>

/* Space is a character without a release, thus it clicks at the press. SDL3 repeats the character while the user holds
 * the key. */
static void click_with_space(lv_event_t *event)
{
    if (lv_event_get_key(event) == ' ' && !emp_key_is_repeated()) {
        /* A callback of the app can delete the widget, thus this is the last step. */
        (void)lv_obj_send_event(lv_event_get_current_target_obj(event), LV_EVENT_CLICKED, NULL);
    }
}

emp_result_t emp_component_on_click(lv_obj_t *widget, lv_event_cb_t callback, void *data)
{
    /* The user can cancel a click: the mouse leaves the widget before the release. */
    lv_obj_set_press_lock(widget, false);
    const bool added = lv_obj_add_event_cb(widget, click_with_space, LV_EVENT_KEY, NULL) != NULL &&
                       lv_obj_add_event_cb(widget, callback, LV_EVENT_CLICKED, data) != NULL;
    return added ? EMP_OK : EMP_ERROR_OUT_OF_MEMORY;
}
