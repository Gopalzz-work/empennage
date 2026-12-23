/* The keyboard focus starts and moves as in a web browser.
 *
 * In LVGL 9.6.1 a group always gives the focus to one of its widgets, also if the user cannot see it. Thus each group has
 * one more object, which has the focus while no widget has it. The object is a screen that no display shows. It is
 * disabled: it gets no key, and LVGL skips it when it searches the next widget. Its place in the group is the place where
 * Tab continues. */

#include "focus_private.h"
#include "window_private.h"

#include <emp_internal/input.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>

typedef struct emp_focus {
    struct emp_focus *next;
    lv_group_t *group;
    lv_display_t *display;
    lv_obj_t *nowhere; /* The object that has the focus while no widget has it. NULL: LVGL deleted the display. */
    lv_obj_t *place;   /* The last widget with the focus. Tab continues here. NULL: Tab continues at nowhere. */
    bool is_watched;   /* place has a callback for its delete event. Without it, only compare the pointer. */
    bool is_moving;    /* The user pressed Tab. */
    bool is_swapped;   /* nowhere and place have each other's places in the group. */
    bool had_ring;     /* The widget showed the focus ring before the window used a different group. */
    bool is_deleted;   /* LVGL can still read the group until the current event ends. */
} emp_focus_t;

static emp_focus_t *first_focus;
static void (*other_work)(void); /* NULL: none. */

/* Does not find a deleted group. */
static emp_focus_t *find_focus(const lv_group_t *group)
{
    emp_focus_t *focus = first_focus;
    while (focus != NULL && (focus->group != group || focus->is_deleted)) {
        focus = focus->next;
    }
    return focus;
}

bool emp_focus_group_is_valid(const lv_group_t *group)
{
    return group != NULL && find_focus(group) != NULL;
}

/* Returns the widget with the focus, or NULL. */
static lv_obj_t *focused_widget(const emp_focus_t *focus)
{
    lv_obj_t *widget = lv_group_get_focused(focus->group);
    return widget != focus->nowhere ? widget : NULL;
}

/* A position outside of the visible part of a list does not matter. */
static bool is_shown(const lv_obj_t *widget)
{
    const lv_obj_t *root = widget;
    for (const lv_obj_t *part = widget; part != NULL; part = lv_obj_get_parent(part)) {
        if (lv_obj_is_hidden(part)) {
            return false;
        }
        root = part;
    }
    lv_display_t *display = lv_obj_get_display(widget);
    return root == lv_display_get_screen_active(display) || root == lv_display_get_layer_top(display) ||
           root == lv_display_get_layer_sys(display) || root == lv_display_get_layer_bottom(display);
}

static void focus_nowhere(const emp_focus_t *focus)
{
    if (focus->nowhere != NULL) {
        lv_group_focus_freeze(focus->group, false); /* LVGL does the same when it deletes the widget. */
        lv_group_focus_obj(focus->nowhere);
    }
}

/* The callback runs before the callbacks of the component and the app, thus their data is still valid. */
static void leave_deleted_widget(lv_event_t *event)
{
    emp_focus_t *focus = lv_event_get_user_data(event);
    lv_obj_t *widget = lv_event_get_current_target_obj(event);
    if (focused_widget(focus) == widget) {
        focus_nowhere(focus);
    }
    if (focus->place != widget) {
        return; /* A callback of the app selected a different widget. */
    }
    if (focus->nowhere != NULL && focused_widget(focus) == NULL && !focus->is_swapped) {
        lv_group_swap_obj(focus->nowhere, widget);
    }
    focus->place = NULL;
    focus->is_watched = false;
    focus->is_swapped = false;
}

/* LVGL 9.6.1 reads released memory if a widget gets a new callback and is deleted in the same event of this widget. Thus
 * call this function only when no widget handles an event. */
static void watch_place(emp_focus_t *focus)
{
    if (focus->is_watched || focus->place == NULL) {
        return;
    }
    if (focused_widget(focus) != focus->place) {
        focus->place = NULL; /* A callback deleted the widget or moved the focus. */
        return;
    }
    const lv_event_code_t code = (lv_event_code_t)((uint32_t)LV_EVENT_DELETE | (uint32_t)LV_EVENT_PREPROCESS);
    focus->is_watched = lv_obj_add_event_cb(focus->place, leave_deleted_widget, code, focus) != NULL;
    if (!focus->is_watched) {
        emp_log(EMP_LOG_ERROR, "There is no memory to follow the keyboard focus.");
    }
}

static void set_place(emp_focus_t *focus, lv_obj_t *widget)
{
    if (focus->place != widget) {
        if (focus->is_watched) {
            (void)lv_obj_remove_event_cb_with_user_data(focus->place, leave_deleted_widget, focus);
        }
        focus->place = widget;
        focus->is_watched = false;
    }
}

static void swap_back(emp_focus_t *focus)
{
    if (focus->is_swapped) {
        focus->is_swapped = false;
        lv_group_swap_obj(focus->nowhere, focus->place);
    }
}

/* LVGL calls it for each new focus. lv_obj_set_hidden gives the focus of the hidden widget to the next one, but the user
 * did not select that widget. Only in this case, LVGL sent LV_EVENT_FOCUSED already: lv_group_focus_obj sends it later. */
static void follow_focus(lv_group_t *group)
{
    emp_focus_t *focus = find_focus(group);
    lv_obj_t *widget = focus != NULL ? focused_widget(focus) : NULL;
    if (widget == NULL) {
        return;
    }
    swap_back(focus);
    const bool is_replacement = !focus->is_moving && focus->is_watched && focus->place != widget &&
                                lv_obj_is_hidden(focus->place) && lv_obj_has_state(widget, LV_STATE_FOCUSED);
    if (is_replacement) {
        focus_nowhere(focus);
        return;
    }
    set_place(focus, widget);
    if (!emp_windows_run_callbacks()) {
        watch_place(focus);
    }
}

/* Also gives the focus to nowhere if LVGL has no widget with the focus. */
static void leave_unseen_widget(const emp_focus_t *focus)
{
    const lv_obj_t *widget = focused_widget(focus);
    if (widget == NULL || !is_shown(widget)) {
        focus_nowhere(focus);
    }
}

void emp_focus_before_key(lv_group_t *group)
{
    emp_focus_t *focus = find_focus(group);
    if (focus == NULL) {
        return;
    }
    lv_obj_t *widget = focused_widget(focus);
    if (widget != NULL) {
        set_place(focus, widget);
    }
    leave_unseen_widget(focus);
}

/* LVGL searches from the object with the focus, thus this object goes to the place of the widget. */
void emp_focus_begin_move(lv_group_t *group)
{
    emp_focus_before_key(group);
    emp_focus_t *focus = find_focus(group);
    if (focus == NULL) {
        return;
    }
    focus->is_moving = true;
    if (focus->nowhere != NULL && focused_widget(focus) == NULL && focus->is_watched &&
        lv_obj_get_group(focus->place) == group) {
        focus->is_swapped = true;
        lv_group_swap_obj(focus->nowhere, focus->place);
    }
}

void emp_focus_end_move(lv_group_t *group)
{
    emp_focus_t *focus = find_focus(group);
    if (focus != NULL) {
        swap_back(focus);
        focus->is_moving = false;
        emp_focus_before_key(group);
    }
}

bool emp_focus_must_move_on(const lv_group_t *group)
{
    const emp_focus_t *focus = find_focus(group);
    const lv_obj_t *widget = focus != NULL ? focused_widget(focus) : NULL;
    return widget != NULL && !is_shown(widget);
}

void emp_focus_leave(lv_group_t *group)
{
    emp_focus_t *focus = find_focus(group);
    if (focus == NULL) {
        return;
    }
    leave_unseen_widget(focus);
    lv_obj_t *widget = focused_widget(focus);
    if (widget != NULL) {
        focus->had_ring = lv_obj_has_state(widget, LV_STATE_FOCUS_KEY);
        (void)lv_obj_send_event(widget, LV_EVENT_DEFOCUSED, NULL); /* A callback can delete the widget. */
    }
}

void emp_focus_enter(lv_group_t *group)
{
    emp_focus_t *focus = find_focus(group);
    if (focus == NULL) {
        return;
    }
    leave_unseen_widget(focus);
    lv_obj_t *widget = focused_widget(focus);
    if (widget == NULL || lv_obj_has_state(widget, LV_STATE_FOCUSED)) {
        return;
    }
    const bool had_ring = focus->had_ring;
    if (lv_obj_send_event(widget, LV_EVENT_FOCUSED, NULL) == LV_RESULT_OK && had_ring) {
        lv_obj_set_focus_key(widget, true);
    }
}

/* --- Create and delete --- */

/* LVGL deletes all screens together with the display. */
static void forget_nowhere(lv_event_t *event)
{
    emp_focus_t *focus = lv_event_get_user_data(event);
    focus->nowhere = NULL;
}

/* Makes a screen of the display, but does not show it. */
static lv_obj_t *make_nowhere(emp_focus_t *focus)
{
    lv_display_t *outer_display = lv_display_get_default();
    lv_display_set_default(focus->display);
    lv_obj_t *nowhere = lv_obj_create(NULL);
    lv_display_set_default(outer_display);
    if (nowhere == NULL) {
        return NULL;
    }
    lv_obj_remove_style_all(nowhere);
    lv_obj_set_clickable(nowhere, false);
    lv_obj_add_state(nowhere, LV_STATE_DISABLED);
    if (lv_obj_add_event_cb(nowhere, forget_nowhere, LV_EVENT_DELETE, focus) == NULL) {
        lv_obj_delete(nowhere);
        return NULL;
    }
    return nowhere;
}

/* Releases the group that place points to, and lets place point to the next one. */
static void release_group(emp_focus_t **place)
{
    emp_focus_t *focus = *place;
    *place = focus->next;
    lv_group_delete(focus->group);
    lv_obj_delete(focus->nowhere);
    emp_free(focus);
}

lv_group_t *emp_focus_group_create(lv_display_t *display)
{
    emp_focus_t *focus = display != NULL ? emp_alloc_zeroed(1, sizeof(*focus)) : NULL;
    if (focus == NULL) {
        return NULL;
    }
    focus->display = display;
    focus->next = first_focus;
    first_focus = focus;
    focus->group = lv_group_create();
    focus->nowhere = focus->group != NULL ? make_nowhere(focus) : NULL;
    if (focus->nowhere != NULL) {
        lv_group_add_obj(focus->group, focus->nowhere);
        lv_group_set_focus_cb(focus->group, follow_focus);
        focus_nowhere(focus);
        if (lv_group_get_focused(focus->group) == focus->nowhere) {
            return focus->group;
        }
    }
    release_group(&first_focus);
    return NULL;
}

/* A widget can get or lose the focus and delete the group in its callback. LVGL then still reads the group, its list of
 * widgets and the object with the focus. Thus nothing leaves the group before emp_focus_end_callbacks. */
void emp_focus_group_delete(lv_group_t *group)
{
    emp_focus_t *focus = find_focus(group);
    if (focus == NULL) {
        return;
    }
    focus->is_deleted = true;
    lv_group_set_focus_cb(group, NULL);
    focus_nowhere(focus);
    set_place(focus, NULL);
    emp_window_t *window = emp_window_of_display(focus->display);
    if (window != NULL && window->keyboard.focus_group == group) {
        emp_window_use_focus_group(window, window->keyboard.own_group);
    }
}

void emp_platform_on_end_callbacks(void (*end_callbacks)(void))
{
    other_work = end_callbacks;
}

void emp_focus_end_callbacks(void)
{
    if (other_work != NULL) {
        other_work(); /* It can delete groups. */
    }
    emp_focus_t **place = &first_focus;
    while (*place != NULL) {
        if ((*place)->is_deleted) {
            release_group(place);
        } else {
            watch_place(*place);
            place = &(*place)->next;
        }
    }
}
