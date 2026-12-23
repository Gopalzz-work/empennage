/* The texts of a component. */

#include "component_private.h"

#include <emp_internal/memory.h>

#include <string.h>

char *emp_component_copy_text(const char *text)
{
    const char *source = text != NULL ? text : "";
    const size_t size = strlen(source) + 1U;
    char *copy = emp_alloc(size);
    if (copy != NULL) {
        (void)memcpy(copy, source, size);
    }
    return copy;
}

/* An app can delete the children of a component, for example with lv_obj_clean. */
static void forget_label(lv_event_t *event)
{
    emp_component_t *component = lv_event_get_user_data(event);
    component->label = NULL;
}

void emp_component_release_text(const emp_component_t *component)
{
    if (component->label != NULL) {
        (void)lv_obj_remove_event_cb(component->label, forget_label); /* It is always there. */
    }
}

static emp_result_t make_label(lv_obj_t *widget, emp_component_t *component)
{
    lv_obj_t *label = lv_label_create(widget);
    if (label == NULL || lv_obj_add_event_cb(label, forget_label, LV_EVENT_DELETE, component) == NULL) {
        lv_obj_delete(label);
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_remove_style_all(label);
    component->label = label;
    return EMP_OK;
}

static emp_result_t set_label(lv_obj_t *widget, emp_component_t *component, const char *text)
{
    if (text[0] == '\0') {
        lv_obj_delete(component->label); /* The label can be NULL. */
        return EMP_OK;
    }
    const emp_result_t result = component->label == NULL ? make_label(widget, component) : EMP_OK;
    if (result != EMP_OK) {
        return result;
    }
    lv_label_set_text(component->label, text);
    return lv_label_get_text(component->label) != NULL ? EMP_OK : EMP_ERROR_OUT_OF_MEMORY;
}

emp_result_t emp_component_set_text(lv_obj_t *widget, emp_component_t *component, const char *text)
{
    /* The app can give a part of the old text or of the old name. LVGL releases the old text before it copies the new
     * one. */
    char *copy = emp_component_copy_text(text);
    if (copy == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    emp_result_t result = set_label(widget, component, copy);
    if (result == EMP_OK) {
        result = emp_accessibility_follow_text(widget, copy);
    }
    emp_free(copy);
    return result;
}

emp_result_t emp_component_add_label(lv_obj_t *parent, const char *text, const emp_style_t *style)
{
    lv_obj_t *label = lv_label_create(parent);
    if (label == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_remove_style_all(label);
    lv_label_set_text(label, text);
    if (lv_label_get_text(label) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    return style != NULL ? emp_style_apply(label, style) : EMP_OK;
}
