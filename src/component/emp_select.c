/* The select component: the closed control and its value. select_private.h describes the other parts. */

#include "select_private.h"

#include <emp_internal/log.h>
#include <emp_internal/memory.h>

#include <string.h>

static void release(void *data);

static const emp_component_type_t select_type = {
    .name = "select",
    .role = EMP_ROLE_SELECT,
    .focusable = true,
    .needs_name = true,
    .data_size = sizeof(emp_select_t),
    .create = lv_obj_create,
    .release = release,
};

/* --- Styles --- */

/* It looks like a text input, because both hold a value. The text uses all space beside the arrow. */
static const emp_style_t base_style = {
    .name = "select",
    .flow = EMP_ROW, .items = EMP_CENTER, .justify = EMP_END, .gap = 2,
    .w = EMP_FULL, .min_w = EMP_TARGET_MIN, .min_h = EMP_TARGET_MIN,
    .radius = EMP_RADIUS_MD, .transition = EMP_TRANSITION_COLORS,
    .bg = EMP_TRANSPARENT, .text_color = EMP_FOREGROUND, .border = 1, .border_color = EMP_INPUT,
    .hover = {.bg = EMP_ACCENT, .bg.mix = 5, .border_color = EMP_INPUT, .border_color.mix = 30},
    .pressed = {.bg = EMP_ACCENT, .bg.mix = 15, .border_color = EMP_INPUT, .border_color.mix = 60},
    .disabled = {.bg = EMP_MUTED, .bg.opacity = 50, .text_color = EMP_FOREGROUND, .text_color.opacity = 50,
                 .border_color = EMP_INPUT, .border_color.opacity = 50},
};

static const emp_style_t size_styles[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "select sm", .h = EMP_CONTROL_SM, .pad_x = 2.5f, .text_size = EMP_TEXT_SM},
    [EMP_SIZE_MD] = {.name = "select md", .h = EMP_CONTROL_MD, .pad_x = 3, .text_size = EMP_TEXT_SM},
    [EMP_SIZE_LG] = {.name = "select lg", .h = EMP_CONTROL_LG, .pad_x = 4, .text_size = EMP_TEXT_BASE},
};

static const emp_style_t label_style = {.name = "select text", .grow = 1};

/* The placeholder and the arrow. In the dark theme, the muted color is not sufficient on the pressed area. */
static const emp_style_t muted_style = {
    .name = "select muted",
    .text_color = EMP_MUTED_FOREGROUND,
    .pressed = {.text_color = EMP_ACCENT_FOREGROUND},
    .disabled = {.text_color = EMP_MUTED_FOREGROUND, .text_color.opacity = 50},
};

/* U+2304, an arrow that points down. Inter has it. */
static const char arrow_text[] = "\xE2\x8C\x84";

/* --- Value --- */

static emp_result_t set_up_label(lv_obj_t *label)
{
    lv_label_set_long_mode(label, LV_LABEL_LONG_MODE_DOTS);
    lv_label_set_max_lines(label, 1);
    lv_obj_move_to_index(label, 0);
    return emp_style_apply(label, &label_style);
}

static emp_result_t set_muted(emp_select_t *select, bool muted)
{
    lv_obj_t *label = select->component.label;
    if (label == NULL || select->has_muted_label == muted) {
        return EMP_OK;
    }
    select->has_muted_label = muted;
    return muted ? emp_style_apply(label, &muted_style) : emp_style_remove(label, &muted_style);
}

/* index is EMP_NO_INDEX for the placeholder. */
static emp_result_t show_item(emp_select_t *select, uint32_t index)
{
    const bool is_item = index != EMP_NO_INDEX;
    const bool had_label = select->component.label != NULL;
    const char *text = is_item ? select->items[index] : select->placeholder;
    emp_result_t result = emp_component_set_text(select->widget, &select->component, text);
    if (result == EMP_OK && !had_label) {
        select->has_muted_label = false;
        result = select->component.label != NULL ? set_up_label(select->component.label) : EMP_OK;
    }
    return result == EMP_OK ? set_muted(select, !is_item) : result;
}

static emp_result_t select_item(emp_select_t *select, uint32_t index)
{
    if (index == select->selected) {
        return EMP_OK;
    }
    const emp_result_t result = show_item(select, index);
    if (result == EMP_OK) {
        select->selected = index;
        emp_select_show_selected(select);
    }
    return result;
}

/* --- Choose --- */

/* The select gets the choice in an event. After each callback, LVGL stops if the app deleted the select. The first
 * callback closes the list, and the focus then returns: a callback of the app can delete the select there. */
typedef struct choice {
    uint32_t index;
    bool is_new;
} choice_t;

void emp_select_choose(const emp_select_t *select, uint32_t index)
{
    choice_t choice = {.index = index};
    (void)lv_obj_send_event(select->widget, LV_EVENT_READY, &choice); /* The caller does nothing after this step. */
}

static void apply_choice(lv_event_t *event)
{
    emp_select_t *select = lv_event_get_user_data(event);
    choice_t *choice = lv_event_get_param(event);
    if (choice == NULL) {
        return; /* The app sent the event. */
    }
    const bool is_new = choice->index != select->selected;
    const emp_result_t result = select_item(select, choice->index);
    if (result != EMP_OK) {
        emp_log(EMP_LOG_ERROR, "The select cannot show the new item: %s.", emp_result_text(result));
    }
    choice->is_new = is_new && result == EMP_OK;
    emp_select_close(select);
}

static void report_choice(lv_event_t *event)
{
    const emp_select_t *select = lv_event_get_user_data(event);
    const choice_t *choice = lv_event_get_param(event);
    if (choice != NULL && choice->is_new && select->on_change != NULL) {
        /* The app can delete the select here, thus this is the last step. */
        select->on_change(select->widget, choice->index, select->component.user_data);
    }
}

/* --- Events --- */

static void click(lv_event_t *event)
{
    emp_select_open(lv_event_get_user_data(event));
}

static void handle_key(lv_event_t *event)
{
    const uint32_t key = lv_event_get_key(event);
    if (key == LV_KEY_UP || key == LV_KEY_DOWN) {
        emp_select_open(lv_event_get_user_data(event));
    }
}

/* The app disabled the select. */
static void change_state(lv_event_t *event)
{
    const emp_select_t *select = lv_event_get_user_data(event);
    if (lv_obj_has_state(lv_event_get_current_target_obj(event), LV_STATE_DISABLED)) {
        emp_select_close(select);
    }
}

static emp_result_t add_events(lv_obj_t *widget, emp_select_t *select)
{
    static const struct {
        lv_event_cb_t callback;
        lv_event_code_t code;
    } events[] = {
        {handle_key, LV_EVENT_KEY},
        {change_state, LV_EVENT_STATE_CHANGED},
        {apply_choice, LV_EVENT_READY},
        {report_choice, LV_EVENT_READY}, /* after apply_choice */
    };
    for (size_t i = 0; i < sizeof(events) / sizeof(events[0]); i++) {
        if (lv_obj_add_event_cb(widget, events[i].callback, events[i].code, select) == NULL) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
    }
    return emp_component_on_click(widget, click, select);
}

/* --- Parts --- */

/* An app can delete the children of a component, for example with lv_obj_clean. */
static void forget_arrow(lv_event_t *event)
{
    emp_select_t *select = lv_event_get_user_data(event);
    select->arrow = NULL;
}

static emp_result_t add_arrow(emp_select_t *select)
{
    lv_obj_t *arrow = lv_label_create(select->widget);
    if (arrow == NULL || lv_obj_add_event_cb(arrow, forget_arrow, LV_EVENT_DELETE, select) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY; /* The caller deletes the select with its children. */
    }
    select->arrow = arrow;
    lv_obj_remove_style_all(arrow);
    lv_label_set_text_static(arrow, arrow_text);
    return emp_style_apply(arrow, &muted_style);
}

static void release(void *data)
{
    emp_select_t *select = data;
    select->widget = NULL;
    emp_select_close(select);
    if (select->arrow != NULL) {
        (void)lv_obj_remove_event_cb(select->arrow, forget_arrow); /* It is always there. */
    }
    emp_free(select->items);
    emp_free(select->texts);
    emp_free(select->placeholder);
}

/* --- Items --- */

/* An item has one line, thus a line feed or a tab becomes a space. Returns the end of the copy. */
static char *copy_line(char *copy, const char *text)
{
    for (const char *next = text; *next != '\0'; next++) {
        const unsigned char byte = (unsigned char)*next;
        *copy = (char)(byte < 0x20U || byte == 0x7FU ? (unsigned char)' ' : byte);
        copy++;
    }
    *copy = '\0';
    return copy + 1;
}

static const char *text_of(const char *item)
{
    return item != NULL ? item : "";
}

static void warn_about_missing_text(const emp_select_desc_t *desc)
{
    for (uint32_t i = 0; i < desc->item_count; i++) {
        if (desc->items[i] == NULL) {
            emp_log(EMP_LOG_WARNING, "Item %u of a select is NULL. Each item without a text is empty.", (unsigned int)i);
            return;
        }
    }
}

static emp_result_t copy_items(emp_select_t *select, const emp_select_desc_t *desc)
{
    if (desc->item_count == 0U) {
        return EMP_OK;
    }
    warn_about_missing_text(desc);
    size_t size = 0;
    for (uint32_t i = 0; i < desc->item_count; i++) {
        const size_t item_size = strlen(text_of(desc->items[i])) + 1U;
        if (item_size > SIZE_MAX - size) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
        size += item_size;
    }
    select->items = emp_alloc_zeroed(desc->item_count, sizeof(*select->items));
    select->texts = emp_alloc(size);
    if (select->items == NULL || select->texts == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    char *copy = select->texts;
    for (uint32_t i = 0; i < desc->item_count; i++) {
        select->items[i] = copy;
        copy = copy_line(copy, text_of(desc->items[i]));
    }
    select->item_count = desc->item_count;
    return EMP_OK;
}

/* --- Create --- */

static uint32_t first_selected(const emp_select_desc_t *desc)
{
    return desc->placeholder != NULL || desc->item_count == 0U ? EMP_NO_INDEX : desc->selected;
}

static emp_result_t check_index(uint32_t index, uint32_t item_count)
{
    if (index == EMP_NO_INDEX || index < item_count) {
        return EMP_OK;
    }
    emp_log(EMP_LOG_ERROR, "A select with %u items has no item %u.", (unsigned int)item_count, (unsigned int)index);
    return EMP_ERROR_INVALID_ARGUMENT;
}

static emp_result_t check(const lv_obj_t *parent, const emp_select_desc_t *desc)
{
    emp_result_t result = emp_component_check(&select_type, parent);
    if (result == EMP_OK) {
        result = emp_component_check_enum(&select_type, "size", (uint32_t)desc->size, EMP_SIZE_COUNT);
    }
    if (result != EMP_OK) {
        return result;
    }
    if (desc->item_count > 0U && desc->items == NULL) {
        emp_log(EMP_LOG_ERROR, "The descriptor of a select has an item_count, but no items.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (desc->item_count > (uint32_t)EMP_SELECT_ITEMS_MAX) {
        emp_log(EMP_LOG_ERROR, "A select cannot have %u items. The limit is %d.", (unsigned int)desc->item_count,
                EMP_SELECT_ITEMS_MAX);
        return EMP_ERROR_LIMIT_REACHED;
    }
    return check_index(first_selected(desc), desc->item_count);
}

static emp_result_t set_up(lv_obj_t *widget, const emp_select_desc_t *desc)
{
    const emp_style_t *const styles[] = {&base_style, &size_styles[desc->size]};
    emp_select_t *select = emp_component_data(widget, &select_type);
    select->widget = widget;
    select->size = desc->size;
    select->selected = first_selected(desc);
    select->on_change = desc->on_change;
    select->placeholder = emp_component_copy_text(desc->placeholder);
    if (select->placeholder == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    (void)copy_line(select->placeholder, select->placeholder); /* The result has the same length. */
    lv_obj_set_state_trickle(widget, true); /* The text and the arrow also show the disabled state. */
    emp_result_t result = copy_items(select, desc);
    if (result == EMP_OK) {
        result = emp_component_set_styles(widget, &select_type, styles, 2, desc->style);
    }
    if (result == EMP_OK) {
        result = show_item(select, select->selected);
    }
    if (result == EMP_OK) {
        result = add_arrow(select);
    }
    return result == EMP_OK ? add_events(widget, select) : result;
}

lv_obj_t *emp_select_create(lv_obj_t *parent, const emp_select_desc_t *desc)
{
    const emp_select_desc_t used = desc != NULL ? *desc : (emp_select_desc_t){0};
    const emp_result_t result = check(parent, &used);
    if (result != EMP_OK) {
        return emp_component_fail(result);
    }
    lv_obj_t *widget = emp_component_create(&select_type, parent);
    if (widget == NULL) {
        return NULL;
    }
    const emp_component_desc_t common = {
        .accessible_name = used.accessible_name,
        .user_data = used.user_data,
        .disabled = used.disabled,
    };
    return emp_component_finish(widget, &common, set_up(widget, &used));
}

/* --- Use --- */

emp_result_t emp_select_set_selected(lv_obj_t *select, uint32_t index)
{
    emp_select_t *data = emp_component_data(select, &select_type);
    if (data == NULL) {
        return emp_component_data_error();
    }
    const emp_result_t result = check_index(index, data->item_count);
    return result == EMP_OK ? select_item(data, index) : result;
}

uint32_t emp_select_selected(const lv_obj_t *select)
{
    const emp_select_t *data = emp_component_data(select, &select_type);
    return data != NULL ? data->selected : EMP_NO_INDEX;
}
