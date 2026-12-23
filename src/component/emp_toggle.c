/* The shared parts of the checkbox and the switch. */

#include "toggle_private.h"

#include <emp_internal/style.h>

/* --- Styles --- */

static const emp_style_t row_style = {
    .name = "toggle",
    .flow = EMP_ROW, .items = EMP_CENTER, .gap = 2,
    .w = EMP_FIT, .h = EMP_FIT, .min_w = EMP_TARGET_MIN, .min_h = EMP_TARGET_MIN,
    .radius = EMP_RADIUS_SM, .transition = EMP_TRANSITION_COLORS, .text_color = EMP_FOREGROUND,
    .disabled = {.text_color = EMP_FOREGROUND, .text_color.opacity = 50},
};

/* Without a text, the indicator can be smaller than the target. */
static const emp_style_t no_text_style = {.name = "toggle without text", .justify = EMP_CENTER};

static const emp_style_t size_styles[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "toggle sm", .text_size = EMP_TEXT_SM},
    [EMP_SIZE_MD] = {.name = "toggle md", .text_size = EMP_TEXT_SM},
    [EMP_SIZE_LG] = {.name = "toggle lg", .text_size = EMP_TEXT_BASE},
};

/* --- Value --- */

static void set_value(emp_toggle_t *toggle, bool on)
{
    toggle->is_on = on;
    if (toggle->off_indicator != NULL) {
        lv_obj_set_hidden(toggle->off_indicator, on);
    }
    if (toggle->on_indicator != NULL) {
        lv_obj_set_hidden(toggle->on_indicator, !on);
    }
}

/* LVGL sends a click for Enter, but Enter does not change the value of a checkbox or a switch. A click from Space has
 * no input device. */
static bool is_from_enter(lv_event_t *event)
{
    const lv_indev_t *device = lv_event_get_indev(event);
    return device != NULL && lv_indev_get_type(device) == LV_INDEV_TYPE_KEYPAD;
}

static void click(lv_event_t *event)
{
    if (is_from_enter(event)) {
        return;
    }
    emp_toggle_t *toggle = lv_event_get_user_data(event);
    set_value(toggle, !toggle->is_on);
    if (toggle->on_change != NULL) {
        /* The app can delete the widget here, thus this is the last step. */
        toggle->on_change(lv_event_get_current_target_obj(event), toggle->is_on, toggle->component.user_data);
    }
}

/* It runs before the class of LVGL sets the pressed state. */
static void ignore_press_of_enter(lv_event_t *event)
{
    if (is_from_enter(event)) {
        lv_event_stop_processing(event);
    }
}

/* --- Indicators --- */

/* An app can delete the children of a component, for example with lv_obj_clean. */
static void forget_indicator(lv_event_t *event)
{
    lv_obj_t **indicator = lv_event_get_user_data(event);
    *indicator = NULL;
}

void emp_toggle_release(void *data)
{
    const emp_toggle_t *toggle = data;
    if (toggle->off_indicator != NULL) {
        (void)lv_obj_remove_event_cb(toggle->off_indicator, forget_indicator); /* It is always there. */
    }
    if (toggle->on_indicator != NULL) {
        (void)lv_obj_remove_event_cb(toggle->on_indicator, forget_indicator);
    }
}

/* The parts are not clickable, thus the full component reacts to the mouse. */
static void make_plain(lv_obj_t *part)
{
    lv_obj_remove_style_all(part);
    lv_obj_set_clickable(part, false);
    lv_obj_set_scrollable(part, false);
}

/* A style that is NULL has no effect. count is at most 4. */
static emp_result_t apply_styles(lv_obj_t *part, const emp_style_t *const *styles, size_t count)
{
    const emp_style_t *used[4];
    size_t used_count = 0;
    for (size_t i = 0; i < count && used_count < sizeof(used) / sizeof(used[0]); i++) {
        if (styles[i] != NULL) {
            used[used_count] = styles[i];
            used_count++;
        }
    }
    return emp_style_apply_list(part, used, used_count);
}

static emp_result_t add_mark(lv_obj_t *box, const emp_indicator_t *look, const emp_style_t *size_style,
                             const emp_style_t *app_style)
{
    lv_obj_t *mark = look->mark_text != NULL ? lv_label_create(box) : lv_obj_create(box);
    if (mark == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    make_plain(mark);
    if (look->mark_text != NULL) {
        lv_label_set_text_static(mark, look->mark_text);
    }
    const emp_style_t *const styles[] = {look->mark, size_style, app_style};
    return apply_styles(mark, styles, 3);
}

static emp_result_t add_indicator(lv_obj_t *widget, emp_toggle_t *toggle, bool on, const emp_toggle_look_t *look,
                                  const emp_toggle_desc_t *desc)
{
    lv_obj_t **indicator = on ? &toggle->on_indicator : &toggle->off_indicator;
    const emp_indicator_t *parts = on ? &look->on : &look->off;
    lv_obj_t *box = lv_obj_create(widget);
    if (box == NULL || lv_obj_add_event_cb(box, forget_indicator, LV_EVENT_DELETE, indicator) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY; /* The caller deletes the widget with its children. */
    }
    *indicator = box;
    make_plain(box);
    lv_obj_set_state_trickle(box, true); /* The mark also shows the states. */
    const emp_style_t *const styles[] = {parts->box, &look->box_sizes[desc->size], desc->box_style,
                                         on ? desc->on_box_style : NULL};
    emp_result_t result = apply_styles(box, styles, 4);
    if (result == EMP_OK && parts->mark != NULL) {
        const emp_style_t *size_style = look->mark_sizes != NULL ? &look->mark_sizes[desc->size] : NULL;
        result = add_mark(box, parts, size_style, desc->mark_style);
    }
    return result;
}

/* --- Create --- */

static emp_result_t add_parts(lv_obj_t *widget, emp_toggle_t *toggle, const emp_toggle_look_t *look,
                              const emp_toggle_desc_t *desc)
{
    lv_obj_set_state_trickle(widget, true); /* The indicators show the states of the component. */
    emp_result_t result = add_indicator(widget, toggle, false, look, desc);
    if (result == EMP_OK) {
        result = add_indicator(widget, toggle, true, look, desc);
    }
    if (result == EMP_OK) {
        result = emp_component_set_text(widget, &toggle->component, desc->text);
    }
    return result;
}

static emp_result_t set_up(lv_obj_t *widget, const emp_component_type_t *type, const emp_toggle_look_t *look,
                           const emp_toggle_desc_t *desc)
{
    const bool has_text = desc->text != NULL && desc->text[0] != '\0';
    const emp_style_t *const styles[] = {&row_style, &size_styles[desc->size], &no_text_style};
    emp_toggle_t *toggle = emp_component_data(widget, type);
    toggle->on_change = desc->on_change;
    emp_result_t result = emp_component_set_styles(widget, type, styles, has_text ? 2 : 3, desc->style);
    if (result == EMP_OK) {
        result = add_parts(widget, toggle, look, desc);
    }
    if (result != EMP_OK) {
        return result;
    }
    set_value(toggle, desc->on);
    const lv_event_code_t press = (lv_event_code_t)((unsigned int)LV_EVENT_PRESSED | (unsigned int)LV_EVENT_PREPROCESS);
    if (lv_obj_add_event_cb(widget, ignore_press_of_enter, press, NULL) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    return emp_component_on_click(widget, click, toggle);
}

lv_obj_t *emp_toggle_create(const emp_component_type_t *type, const emp_toggle_look_t *look, lv_obj_t *parent,
                            const emp_toggle_desc_t *desc)
{
    emp_result_t result = emp_component_check(type, parent);
    if (result == EMP_OK) {
        result = emp_component_check_enum(type, "size", (uint32_t)desc->size, EMP_SIZE_COUNT);
    }
    if (result != EMP_OK) {
        return emp_component_fail(result);
    }
    lv_obj_t *widget = emp_component_create(type, parent);
    if (widget == NULL) {
        return NULL;
    }
    return emp_component_finish(widget, &desc->common, set_up(widget, type, look, desc));
}

/* --- Set and get --- */

emp_result_t emp_toggle_set(lv_obj_t *widget, const emp_component_type_t *type, bool on)
{
    emp_toggle_t *toggle = emp_component_data(widget, type);
    if (toggle == NULL) {
        return emp_component_data_error();
    }
    set_value(toggle, on);
    return EMP_OK;
}

bool emp_toggle_is_on(const lv_obj_t *widget, const emp_component_type_t *type)
{
    const emp_toggle_t *toggle = emp_component_data(widget, type);
    return toggle != NULL && toggle->is_on;
}
