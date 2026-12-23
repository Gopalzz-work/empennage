/* Overlays: their order, their focus groups and the ways to close them. */

#include "overlay_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/input.h>
#include <emp_internal/memory.h>

#include <stdbool.h>
#include <stddef.h>

typedef struct overlay {
    struct overlay *older; /* the next one in the list of all windows */
    lv_obj_t *widget;
    lv_obj_t *owner;
    lv_group_t *group;        /* NULL: the display has no keyboard of Empennage. */
    lv_group_t *window_group; /* the group of the UI below all overlays of the window */
    void (*on_dismiss)(lv_obj_t *overlay, void *data);
    void *data;
} overlay_t;

/* The overlays of all windows, the newest one first. LVGL can delete the widgets in each order when a window closes.
 * Thus this list, and not the widget tree, tells which overlays exist. */
static overlay_t *newest;

/* TODO(#43): replace these two functions with emp_focus_group_create and emp_focus_group_delete. */
static lv_group_t *emp_focus_group_create(lv_display_t *display)
{
    (void)display;
    return lv_group_create();
}

static void delete_later(lv_timer_t *timer)
{
    lv_group_delete(lv_timer_get_user_data(timer));
}

static void emp_focus_group_delete(lv_group_t *group)
{
    if (group != NULL) {
        lv_group_remove_all_objs(group);
        lv_timer_set_repeat_count(lv_timer_create(delete_later, 0, group), 1);
    }
}

/* --- Find --- */

static overlay_t *newest_of(const lv_display_t *display)
{
    overlay_t *overlay = newest;
    while (overlay != NULL && lv_obj_get_display(overlay->widget) != display) {
        overlay = overlay->older;
    }
    return overlay;
}

static overlay_t *overlay_of(const lv_obj_t *widget)
{
    overlay_t *overlay = newest;
    while (overlay != NULL && overlay->widget != widget) {
        overlay = overlay->older;
    }
    return overlay;
}

static overlay_t *overlay_around(const lv_obj_t *widget)
{
    overlay_t *overlay = NULL;
    for (const lv_obj_t *place = widget; place != NULL && overlay == NULL; place = lv_obj_get_parent(place)) {
        overlay = overlay_of(place);
    }
    return overlay;
}

lv_obj_t *emp_overlay_find(const lv_obj_t *widget)
{
    const overlay_t *overlay = overlay_around(widget);
    return overlay != NULL ? overlay->widget : NULL;
}

static lv_group_t *window_group(const lv_display_t *display)
{
    const overlay_t *overlay = newest_of(display);
    return overlay != NULL ? overlay->window_group : emp_display_focus_group(display);
}

lv_group_t *emp_overlay_focus_group(const lv_obj_t *widget)
{
    const overlay_t *overlay = overlay_around(widget);
    return overlay != NULL ? overlay->group : window_group(lv_obj_get_display(widget));
}

/* --- Close --- */

static void remove_from_list(const overlay_t *overlay)
{
    overlay_t **place = &newest;
    while (*place != NULL && *place != overlay) {
        place = &(*place)->older;
    }
    emp_assert(*place == overlay, "The list contains each overlay.");
    *place = overlay->older;
}

/* Gives the keyboard to the overlay or to the UI below. */
static emp_result_t return_keyboard(lv_display_t *display, const overlay_t *closed)
{
    const overlay_t *next = newest_of(display);
    const emp_result_t result = emp_display_set_cancel_widget(display, next != NULL ? next->widget : NULL);
    return result == EMP_OK ? emp_display_set_focus_group(display, next != NULL ? next->group : closed->window_group)
                            : result;
}

/* Runs before the callbacks of the owner itself. The focus can return to the owner, and its data must exist then. */
static void delete_with_owner(lv_event_t *event)
{
    const overlay_t *overlay = lv_event_get_user_data(event);
    lv_obj_delete(overlay->widget);
}

static void delete_overlay(lv_event_t *event)
{
    overlay_t *overlay = lv_event_get_user_data(event);
    lv_display_t *display = lv_obj_get_display(overlay->widget);
    remove_from_list(overlay);
    (void)lv_obj_remove_event_cb_with_user_data(overlay->owner, delete_with_owner, overlay); /* It can be missing. */
    /* A window that closes has no keyboard any more. An overlay below the newest one has no keyboard either. */
    if (overlay->group != NULL && emp_display_focus_group(display) == overlay->group) {
        const emp_result_t result = return_keyboard(display, overlay);
        emp_assert(result == EMP_OK, "The older focus group exists until its overlay or its window closes.");
        (void)result; /* A release build has no assertions. */
    }
    emp_focus_group_delete(overlay->group);
    emp_free(overlay);
}

/* --- Create --- */

static void dismiss(lv_event_t *event)
{
    const overlay_t *overlay = lv_event_get_user_data(event);
    if (overlay->on_dismiss != NULL && lv_event_get_target_obj(event) == overlay->widget) {
        /* The callback can delete the overlay, thus this is the last step. */
        overlay->on_dismiss(overlay->widget, overlay->data);
    }
}

static bool add_events(overlay_t *overlay)
{
    lv_obj_t *widget = overlay->widget;
    const lv_event_code_t first = (lv_event_code_t)((unsigned int)LV_EVENT_DELETE | (unsigned int)LV_EVENT_PREPROCESS);
    return lv_obj_add_event_cb(widget, dismiss, LV_EVENT_CANCEL, overlay) != NULL &&
           lv_obj_add_event_cb(widget, dismiss, LV_EVENT_CLICKED, overlay) != NULL &&
           lv_obj_add_event_cb(overlay->owner, delete_with_owner, first, overlay) != NULL;
}

/* Returns NULL if there is no memory. */
static overlay_t *make_overlay(lv_obj_t *owner)
{
    lv_display_t *display = lv_obj_get_display(owner);
    overlay_t *overlay = emp_alloc_zeroed(1, sizeof(*overlay));
    if (overlay == NULL) {
        return NULL;
    }
    overlay->owner = owner;
    overlay->window_group = window_group(display);
    overlay->group = overlay->window_group != NULL ? emp_focus_group_create(display) : NULL;
    const bool has_group = overlay->group != NULL || overlay->window_group == NULL;
    overlay->widget = has_group ? lv_obj_create(lv_display_get_layer_top(display)) : NULL;
    if (overlay->widget == NULL ||
        lv_obj_add_event_cb(overlay->widget, delete_overlay, LV_EVENT_DELETE, overlay) == NULL) {
        lv_obj_delete(overlay->widget);
        emp_focus_group_delete(overlay->group);
        emp_free(overlay);
        return NULL;
    }
    overlay->older = newest;
    newest = overlay;
    return overlay;
}

lv_obj_t *emp_overlay_create(lv_obj_t *owner)
{
    overlay_t *overlay = make_overlay(owner);
    if (overlay == NULL) {
        return NULL;
    }
    lv_obj_t *widget = overlay->widget;
    if (!add_events(overlay)) {
        lv_obj_delete(widget);
        return NULL;
    }
    lv_obj_remove_style_all(widget);
    lv_obj_set_scrollable(widget, false);
    lv_obj_set_press_lock(widget, false);      /* A press that ends on the content is not a click beside it. */
    lv_obj_set_click_focusable(widget, false); /* A click does not take the focus from the content. */
    return widget;
}

/* --- Open --- */

/* The user can hold the mouse button or a finger on a slider below the overlay. The slider must not move any more. */
static void end_press(const lv_display_t *display)
{
    for (lv_indev_t *device = lv_indev_get_next(NULL); device != NULL; device = lv_indev_get_next(device)) {
        if (lv_indev_get_display(device) == display && lv_indev_get_type(device) == LV_INDEV_TYPE_POINTER &&
            lv_indev_get_state(device) == LV_INDEV_STATE_PRESSED) {
            lv_indev_wait_release(device);
        }
    }
}

emp_result_t emp_overlay_open(lv_obj_t *overlay, void (*on_dismiss)(lv_obj_t *overlay, void *data), void *data)
{
    overlay_t *opened = overlay_of(overlay);
    emp_assert(opened != NULL, "emp_overlay_create made the widget.");
    opened->on_dismiss = on_dismiss;
    opened->data = data;
    lv_display_t *display = lv_obj_get_display(overlay);
    end_press(display);
    if (opened->group == NULL) {
        return EMP_OK;
    }
    const emp_result_t result = emp_display_set_cancel_widget(display, overlay);
    return result == EMP_OK ? emp_display_set_focus_group(display, opened->group) : result;
}
