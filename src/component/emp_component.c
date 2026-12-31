/* Create, find and delete a component. */

#include "component_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/component_value.h>
#include <emp_internal/core.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>

/* --- Checks --- */

emp_result_t emp_component_check(const emp_component_type_t *type, const lv_obj_t *parent)
{
    const emp_result_t result = emp_check_ui_call();
    if (result != EMP_OK) {
        return result;
    }
    if (parent == NULL) {
        emp_log(EMP_LOG_ERROR, "A %s needs a parent, for example the screen of a window.", type->name);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return EMP_OK;
}

emp_result_t emp_component_check_enum(const emp_component_type_t *type, const char *field, uint32_t value,
                                      uint32_t count)
{
    if (value < count) {
        return EMP_OK;
    }
    emp_log(EMP_LOG_ERROR, "The descriptor of a %s has the wrong value %u in the field %s.", type->name,
            (unsigned int)value, field);
    return EMP_ERROR_INVALID_ARGUMENT;
}

emp_result_t emp_component_check_limit(const emp_component_type_t *type, const char *field, uint32_t count, int limit)
{
    if (count <= (uint32_t)limit) {
        return EMP_OK;
    }
    emp_log(EMP_LOG_ERROR, "The descriptor of a %s has the value %u in the field %s. The limit is %d.", type->name,
            (unsigned int)count, field, limit);
    return EMP_ERROR_LIMIT_REACHED;
}

lv_obj_t *emp_component_fail(emp_result_t error)
{
    emp_error_set(error);
    return NULL;
}

/* --- Data --- */

void *emp_component_event_data(const lv_obj_t *widget, lv_event_cb_t callback)
{
    /* The LVGL functions that read the events take a pointer without const, but they do not change the widget. */
    lv_obj_t *source = (lv_obj_t *)(uintptr_t)widget;
    const uint32_t event_count = lv_obj_get_event_count(source);
    for (uint32_t i = 0; i < event_count; i++) {
        lv_event_dsc_t *event = lv_obj_get_event_dsc(source, i);
        if (lv_event_dsc_get_cb(event) == callback) {
            return lv_event_dsc_get_user_data(event);
        }
    }
    return NULL;
}

static void delete_component(lv_event_t *event)
{
    emp_component_t *component = lv_event_get_user_data(event);
    emp_component_release_text(component);
    if (component->type->release != NULL) {
        component->type->release(component);
    }
    emp_free(component);
}

void *emp_component_data(const lv_obj_t *widget, const emp_component_type_t *type)
{
    if (emp_check_ui_call() != EMP_OK) {
        return NULL;
    }
    emp_component_t *component = widget != NULL ? emp_component_event_data(widget, delete_component) : NULL;
    if (component == NULL || component->type != type) {
        emp_log(EMP_LOG_ERROR, "The widget is not a %s of Empennage.", type->name);
        return NULL;
    }
    return component;
}

emp_role_t emp_component_role(const lv_obj_t *widget)
{
    const bool is_valid = emp_check_ui_call() == EMP_OK && widget != NULL;
    const emp_component_t *component = is_valid ? emp_component_event_data(widget, delete_component) : NULL;
    return component != NULL ? component->type->role : EMP_ROLE_NONE;
}

emp_result_t emp_component_data_error(void)
{
    const emp_result_t result = emp_check_ui_call();
    return result != EMP_OK ? result : EMP_ERROR_INVALID_ARGUMENT;
}

/* --- Create --- */

lv_obj_t *emp_component_create(const emp_component_type_t *type, lv_obj_t *parent)
{
    emp_assert(type->data_size >= sizeof(emp_component_t), "The data of a component starts with emp_component_t.");
    emp_component_t *component = emp_alloc_zeroed(1, type->data_size);
    if (component == NULL) {
        return emp_component_fail(EMP_ERROR_OUT_OF_MEMORY);
    }
    component->type = type;
    lv_obj_t *widget = type->create(parent);
    if (widget == NULL || lv_obj_add_event_cb(widget, delete_component, LV_EVENT_DELETE, component) == NULL) {
        lv_obj_delete(widget);
        emp_free(component);
        return emp_component_fail(EMP_ERROR_OUT_OF_MEMORY);
    }
    lv_obj_remove_style_all(widget);
    lv_obj_set_scrollable(widget, false);
    return widget;
}

emp_result_t emp_component_add_events(lv_obj_t *widget, const emp_component_event_t *events, size_t count, void *data)
{
    for (size_t i = 0; i < count; i++) {
        if (lv_obj_add_event_cb(widget, events[i].callback, (lv_event_code_t)events[i].code, data) == NULL) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
    }
    return EMP_OK;
}

void emp_component_make_part(lv_obj_t *part)
{
    lv_obj_remove_style_all(part);
    lv_obj_set_scrollable(part, false);
    lv_obj_set_clickable(part, false);
}

static emp_result_t finish(lv_obj_t *widget, const emp_component_desc_t *desc)
{
    emp_component_t *component = emp_component_event_data(widget, delete_component);
    component->user_data = desc->user_data;
    const char *text = component->label != NULL ? lv_label_get_text(component->label) : NULL;
    emp_result_t result = emp_accessibility_start(widget, component->type->role, desc->accessible_name, text);
    if (result != EMP_OK) {
        return result;
    }
    if (component->type->needs_name && emp_accessibility_name(widget)[0] == '\0') {
        emp_log(EMP_LOG_WARNING, "A %s has no text and no accessible_name, thus a screen reader has no name for it.",
                component->type->name);
    }
    lv_obj_set_state(widget, LV_STATE_DISABLED, desc->disabled);
    return component->type->focusable ? emp_component_join_focus(widget) : EMP_OK;
}

lv_obj_t *emp_component_finish(lv_obj_t *widget, const emp_component_desc_t *desc, emp_result_t result)
{
    const emp_result_t last_result = result == EMP_OK ? finish(widget, desc) : result;
    if (last_result != EMP_OK) {
        lv_obj_delete(widget);
        return emp_component_fail(last_result);
    }
    return widget;
}
