/* Numbers for widgets. An agent cannot use a pointer: the app can delete the widget, and a new widget can get its address.
 * Thus each widget that an agent saw has a number and a callback for its deletion. */

#include "mcp_private.h"

#include <emp_internal/memory.h>

typedef struct entry {
    lv_obj_t *widget;
    uint32_t number;
} entry_t;

/* The list is empty after emp_stop, because the last deletion releases it. */
static entry_t *entries;
static size_t entry_count;
static size_t entry_capacity;
static uint32_t last_number;

static void forget(lv_event_t *event)
{
    const lv_obj_t *widget = lv_event_get_target_obj(event); /* The event can also come from a child. */
    for (size_t i = 0; i < entry_count; i++) {
        if (entries[i].widget == widget) {
            const uint32_t number = entries[i].number;
            entry_count--;
            entries[i] = entries[entry_count];
            emp_mcp_preview_forget(number);
            break;
        }
    }
    if (entry_count == 0U) {
        emp_free(entries);
        entries = NULL;
        entry_capacity = 0;
    }
}

uint32_t emp_mcp_number_of(lv_obj_t *widget)
{
    for (size_t i = 0; i < entry_count; i++) {
        if (entries[i].widget == widget) {
            return entries[i].number;
        }
    }
    if (entry_count == entry_capacity) {
        const size_t capacity = entry_capacity == 0U ? 64U : entry_capacity * 2U;
        entry_t *larger = emp_realloc(entries, capacity * sizeof(*larger));
        if (larger == NULL) {
            return 0;
        }
        entries = larger;
        entry_capacity = capacity;
    }
    if (lv_obj_add_event_cb(widget, forget, LV_EVENT_DELETE, NULL) == NULL) {
        return 0;
    }
    last_number++;
    entries[entry_count] = (entry_t){.widget = widget, .number = last_number};
    entry_count++;
    return last_number;
}

lv_obj_t *emp_mcp_widget_of(uint32_t number)
{
    for (size_t i = 0; i < entry_count; i++) {
        if (entries[i].number == number) {
            return entries[i].widget;
        }
    }
    return NULL;
}

lv_obj_t *emp_mcp_lay_out(uint32_t number)
{
    lv_obj_t *widget = emp_mcp_widget_of(number);
    if (widget != NULL) {
        lv_obj_update_layout(widget);
    }
    return emp_mcp_widget_of(number);
}
