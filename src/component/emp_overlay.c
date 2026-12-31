/* Overlays: their order, their focus groups and the ways to close them. */

#include "overlay_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/component_value.h>
#include <emp_internal/input.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>

#include <stdbool.h>
#include <stddef.h>

typedef struct overlay {
    struct overlay *older; /* the next one in the list of all windows */
    lv_obj_t *widget;
    lv_obj_t *owner;          /* NULL: LVGL deleted it before the overlay had a callback for this event. */
    lv_anim_t *mark;          /* It tells if LVGL deletes the owner before that time. See mark_owner. */
    bool has_reported;        /* The log has the message of watch_owner. */
    lv_group_t *group;        /* NULL: the display has no keyboard of Empennage. */
    lv_group_t *window_group; /* the group of the UI below all overlays of the window */
    bool takes_enter;         /* See emp_overlay_take_enter. */
    void (*on_dismiss)(lv_obj_t *overlay, void *data);
    void *data;
} overlay_t;

/* The overlays of all windows, the newest one first. LVGL can delete the widgets in each order when a window closes.
 * Thus this list, and not the widget tree, tells which overlays exist. */
static overlay_t *newest;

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

lv_obj_t *emp_component_overlay(const lv_display_t *display)
{
    const overlay_t *overlay = newest_of(display);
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

/* overlay is NULL for the UI below all overlays. */
static emp_result_t give_keyboard(lv_display_t *display, const overlay_t *overlay, lv_group_t *group)
{
    lv_obj_t *widget = overlay != NULL ? overlay->widget : NULL;
    emp_result_t result = emp_display_set_cancel_widget(display, widget);
    if (result == EMP_OK) {
        result = emp_display_set_enter_widget(display, overlay != NULL && overlay->takes_enter ? widget : NULL);
    }
    return result == EMP_OK ? emp_display_set_focus_group(display, group) : result;
}

/* Gives the keyboard to the overlay or to the UI below. */
static emp_result_t return_keyboard(lv_display_t *display, const overlay_t *closed)
{
    const overlay_t *next = newest_of(display);
    return give_keyboard(display, next, next != NULL ? next->group : closed->window_group);
}

/* --- Owner --- */

/* Runs before the callbacks of the owner itself. The focus can return to the owner, and its data must exist then. */
static void delete_with_owner(lv_event_t *event)
{
    const overlay_t *overlay = lv_event_get_user_data(event);
    lv_obj_delete(overlay->widget);
}

/* LVGL deletes the animations of a widget together with it. */
static void lose_owner(lv_anim_t *mark)
{
    overlay_t *overlay = lv_anim_get_user_data(mark);
    overlay->mark = NULL;
    overlay->owner = NULL;
}

/* LVGL 9.6.1 reads released memory if a widget gets a new callback and is deleted in the same event of this widget. The
 * owner can handle an event now. Thus it gets the callback later, in end_callbacks. Until then, it has an animation that
 * changes nothing. */
static bool mark_owner(overlay_t *overlay)
{
    lv_anim_t mark;
    lv_anim_init(&mark);
    lv_anim_set_var(&mark, overlay->owner);
    lv_anim_set_duration(&mark, 60000);
    lv_anim_set_repeat_count(&mark, LV_ANIM_REPEAT_INFINITE); /* Without memory, end_callbacks needs it again. */
    lv_anim_set_deleted_cb(&mark, lose_owner);
    lv_anim_set_user_data(&mark, overlay);
    overlay->mark = lv_anim_start(&mark);
    return overlay->mark != NULL;
}

/* The owner can have more animations, thus the code deletes only the one with a different variable. */
static void remove_mark(overlay_t *overlay)
{
    lv_anim_t *mark = overlay->mark;
    if (mark != NULL) {
        overlay->mark = NULL;
        lv_anim_set_deleted_cb(mark, NULL);
        lv_anim_set_var(mark, overlay);
        (void)lv_anim_delete(overlay, NULL); /* It always finds the animation. */
    }
}

/* If there is no memory, the overlay keeps its mark, and the next call of end_callbacks tries again. */
static void watch_owner(overlay_t *overlay)
{
    const lv_event_code_t first = (lv_event_code_t)((unsigned int)LV_EVENT_DELETE | (unsigned int)LV_EVENT_PREPROCESS);
    if (lv_obj_add_event_cb(overlay->owner, delete_with_owner, first, overlay) != NULL) {
        remove_mark(overlay);
    } else if (!overlay->has_reported) {
        overlay->has_reported = true;
        emp_log(EMP_LOG_ERROR, "There is no memory for a callback of a dialog or a list. Empennage tries again.");
    }
}

static overlay_t *find_without_owner(void)
{
    overlay_t *overlay = newest;
    while (overlay != NULL && overlay->owner != NULL) {
        overlay = overlay->older;
    }
    return overlay;
}

/* No widget handles an event now. */
static void end_callbacks(void)
{
    for (overlay_t *overlay = newest; overlay != NULL; overlay = overlay->older) {
        if (overlay->mark != NULL) {
            watch_owner(overlay);
        }
    }
    /* A callback of the app for the deletion can delete more overlays, thus each round starts again. */
    for (const overlay_t *lost = find_without_owner(); lost != NULL; lost = find_without_owner()) {
        lv_obj_delete(lost->widget);
    }
}

/* --- Delete --- */

static void delete_overlay(lv_event_t *event)
{
    overlay_t *overlay = lv_event_get_user_data(event);
    lv_display_t *display = lv_obj_get_display(overlay->widget);
    remove_from_list(overlay);
    remove_mark(overlay);
    if (overlay->owner != NULL) {
        (void)lv_obj_remove_event_cb_with_user_data(overlay->owner, delete_with_owner, overlay); /* It can be missing. */
    }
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
    return lv_obj_add_event_cb(widget, dismiss, LV_EVENT_CANCEL, overlay) != NULL &&
           lv_obj_add_event_cb(widget, dismiss, LV_EVENT_CLICKED, overlay) != NULL && mark_owner(overlay);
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
    emp_platform_on_end_callbacks(end_callbacks);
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

void emp_overlay_take_enter(lv_obj_t *overlay)
{
    overlay_t *taker = overlay_of(overlay);
    emp_assert(taker != NULL, "emp_overlay_create made the widget.");
    if (taker != NULL) {
        taker->takes_enter = true;
    }
}

emp_result_t emp_overlay_open(lv_obj_t *overlay, void (*on_dismiss)(lv_obj_t *overlay, void *data), void *data)
{
    overlay_t *opened = overlay_of(overlay);
    if (opened == NULL) {
        return EMP_ERROR_INVALID_ARGUMENT; /* emp_overlay_create did not make the widget. */
    }
    opened->on_dismiss = on_dismiss;
    opened->data = data;
    lv_display_t *display = lv_obj_get_display(overlay);
    end_press(display);
    if (opened->group == NULL) {
        return EMP_OK;
    }
    return give_keyboard(display, opened, opened->group);
}
