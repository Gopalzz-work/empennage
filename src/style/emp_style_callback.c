/* The callbacks of the style module on the widgets of the app.
 *
 * LVGL 9.6.1 reads released memory if a widget gets a new callback and is deleted in the same event of this widget. An app
 * can apply a style and delete the widget in one event. Thus a new callback waits here while a callback of the widget
 * runs. A timer then gives it to LVGL, before the next frame. */

#include "style_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>

enum { RETRY_TIME = 100 }; /* milliseconds, if there is no memory */

typedef struct waiting {
    struct waiting *next;
    lv_obj_t *widget;
    lv_anim_t *mark; /* An animation of the widget that changes nothing. LVGL deletes it together with the widget. */
    emp_style_callback_t callback;
} waiting_t;

static waiting_t *first; /* in the order of the calls */
static lv_timer_t *timer; /* NULL: no callback waits. */
static emp_widget_facts_t widget_facts;

void emp_style_set_widget_facts(const emp_widget_facts_t *facts)
{
    widget_facts = *facts;
}

/* A removed callback stays in the list of LVGL until the event ends, but its data does not exist any more. */
static bool has_function(lv_event_dsc_t *event, lv_event_cb_t function)
{
    return lv_event_dsc_get_cb(event) == function && !widget_facts.is_removed(event);
}

static bool add_now(lv_obj_t *widget, const emp_style_callback_t *callback)
{
    return lv_obj_add_event_cb(widget, callback->function, callback->code, callback->data) != NULL;
}

/* --- The list --- */

static void remove_from_list(const waiting_t *waiting)
{
    waiting_t **place = &first;
    while (*place != NULL && *place != waiting) {
        place = &(*place)->next;
    }
    if (*place != NULL) {
        *place = waiting->next;
    }
}

/* The widget can have more animations, thus the code deletes only the one with a different variable. */
static void remove_waiting(waiting_t *waiting)
{
    remove_from_list(waiting);
    if (waiting->mark != NULL) {
        lv_anim_set_deleted_cb(waiting->mark, NULL);
        lv_anim_set_var(waiting->mark, waiting);
        (void)lv_anim_delete(waiting, NULL); /* It always finds the animation. */
    }
    emp_free(waiting);
}

/* LVGL deletes the widget, or the app deletes all animations of the widget with lv_anim_delete(widget, NULL). In the second
 * case, nothing would tell about a deletion later. Thus the widget gets the callback now, and the app must not delete the
 * widget in the same event. */
static void lose_mark(lv_anim_t *mark)
{
    waiting_t *waiting = lv_anim_get_user_data(mark);
    lv_obj_t *widget = waiting->widget;
    const emp_style_callback_t callback = waiting->callback;
    waiting->mark = NULL;
    remove_waiting(waiting);
    if (!widget_facts.is_deleting(widget)) {
        if (add_now(widget, &callback)) {
            return;
        }
        emp_log(EMP_LOG_ERROR, "A widget loses a part of its style, because there is no memory.");
    }
    if (callback.release != NULL) {
        callback.release(widget, callback.data);
    }
}

/* --- The end of the event --- */

/* Returns false if there is no memory, or if a callback of the widget still runs. */
static bool add_all_of(lv_obj_t *widget)
{
    bool complete = !widget_facts.runs_callback(widget);
    waiting_t *waiting = first;
    while (waiting != NULL && complete) {
        waiting_t *next = waiting->next;
        if (waiting->widget == widget) {
            complete = add_now(widget, &waiting->callback);
            if (complete) {
                remove_waiting(waiting);
            }
        }
        waiting = next;
    }
    return complete;
}

static void end_wait(lv_timer_t *used)
{
    uint32_t count = 0;
    for (const waiting_t *waiting = first; waiting != NULL; waiting = waiting->next) {
        count++;
    }
    bool complete = true;
    for (; count > 0U && first != NULL && complete; count--) {
        lv_obj_t *widget = first->widget;
        complete = add_all_of(widget);
        if (complete) {
            /* The callbacks missed the events until now. A callback of the app can delete widgets here. */
            lv_obj_refresh_style(widget, LV_PART_ANY, LV_STYLE_PROP_ANY);
        }
    }
    if (first == NULL) {
        lv_timer_delete(used);
        timer = NULL;
    }
}

/* LVGL runs the newest timer first, thus this one runs before the timer that draws a frame. */
static bool start_timer(void)
{
    if (timer == NULL) {
        timer = lv_timer_create(end_wait, RETRY_TIME, NULL);
    }
    if (timer != NULL) {
        lv_timer_ready(timer);
    }
    return timer != NULL;
}

static emp_result_t wait_for_end(lv_obj_t *widget, const emp_style_callback_t *callback)
{
    waiting_t *waiting = start_timer() ? emp_alloc_zeroed(1, sizeof(*waiting)) : NULL;
    if (waiting == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY; /* The timer deletes itself. */
    }
    waiting->widget = widget;
    waiting->callback = *callback;
    lv_anim_t mark;
    lv_anim_init(&mark);
    lv_anim_set_var(&mark, widget);
    lv_anim_set_duration(&mark, RETRY_TIME);
    lv_anim_set_repeat_count(&mark, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_deleted_cb(&mark, lose_mark);
    lv_anim_set_user_data(&mark, waiting);
    waiting->mark = lv_anim_start(&mark);
    if (waiting->mark == NULL) {
        emp_free(waiting);
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    waiting_t **end = &first;
    while (*end != NULL) {
        end = &(*end)->next;
    }
    *end = waiting;
    return EMP_OK;
}

/* --- For the other files --- */

emp_result_t emp_style_callback_add(lv_obj_t *widget, const emp_style_callback_t *callback)
{
    if (widget_facts.runs_callback(widget)) {
        return wait_for_end(widget, callback);
    }
    return add_now(widget, callback) ? EMP_OK : EMP_ERROR_OUT_OF_MEMORY;
}

/* Returns the callback of the widget with this index in the list, or NULL. */
static waiting_t *find_waiting(const lv_obj_t *widget, uint32_t index)
{
    uint32_t left = index;
    waiting_t *waiting = first;
    while (waiting != NULL && (waiting->widget != widget || left > 0U)) {
        left -= waiting->widget == widget ? 1U : 0U;
        waiting = waiting->next;
    }
    return waiting;
}

void emp_style_callback_remove(lv_obj_t *widget, lv_event_cb_t function, void *data)
{
    waiting_t *waiting = first;
    while (waiting != NULL) {
        waiting_t *next = waiting->next;
        if (waiting->widget == widget && waiting->callback.function == function && waiting->callback.data == data) {
            remove_waiting(waiting);
        }
        waiting = next;
    }
    (void)lv_obj_remove_event_cb_with_user_data(widget, function, data);
}

uint32_t emp_style_callback_count(lv_obj_t *widget)
{
    uint32_t count = lv_obj_get_event_count(widget);
    for (const waiting_t *waiting = first; waiting != NULL; waiting = waiting->next) {
        count += waiting->widget == widget ? 1U : 0U;
    }
    return count;
}

void *emp_style_callback_data(lv_obj_t *widget, uint32_t index, lv_event_cb_t function)
{
    const uint32_t event_count = lv_obj_get_event_count(widget);
    if (index < event_count) {
        lv_event_dsc_t *event = lv_obj_get_event_dsc(widget, index);
        return has_function(event, function) ? lv_event_dsc_get_user_data(event) : NULL;
    }
    const waiting_t *waiting = find_waiting(widget, index - event_count);
    return waiting != NULL && waiting->callback.function == function ? waiting->callback.data : NULL;
}

bool emp_style_callback_exists(lv_obj_t *widget, lv_event_cb_t function)
{
    bool found = false;
    const uint32_t event_count = lv_obj_get_event_count(widget);
    for (uint32_t i = 0; i < event_count && !found; i++) {
        found = has_function(lv_obj_get_event_dsc(widget, i), function);
    }
    for (const waiting_t *waiting = first; waiting != NULL && !found; waiting = waiting->next) {
        found = waiting->widget == widget && waiting->callback.function == function;
    }
    return found;
}

bool emp_style_callback_waits_for_style(lv_obj_t *widget)
{
    bool found = false;
    const uint32_t event_count = lv_obj_get_event_count(widget);
    for (uint32_t i = 0; i < event_count && !found; i++) {
        lv_event_dsc_t *event = lv_obj_get_event_dsc(widget, i);
        found = widget_facts.gets_event(event, LV_EVENT_STYLE_CHANGED) &&
                !emp_layout_is_watch(lv_event_dsc_get_cb(event));
    }
    return found;
}

void emp_style_callbacks_stop(void)
{
    while (first != NULL) {
        lv_obj_t *widget = first->widget;
        const emp_style_callback_t callback = first->callback;
        remove_waiting(first);
        if (callback.release != NULL) {
            callback.release(widget, callback.data);
        }
    }
    if (timer != NULL) {
        lv_timer_delete(timer);
        timer = NULL;
    }
}
