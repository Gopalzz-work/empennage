/* The label component. The widget itself is the LVGL label, thus the app can set its width and its line breaks. */

#include "component_private.h"

#include <emp_internal/memory.h>
#include <empennage/label.h>

typedef struct label {
    emp_component_t component;
} label_t;

static const emp_component_type_t label_type = {
    .name = "label",
    .role = EMP_ROLE_TEXT,
    .data_size = sizeof(label_t),
    .create = lv_label_create,
};

/* A variant without a color has the text color of its parent. Thus it is also correct on a card or on a primary area. */
static const emp_style_t variant_styles[] = {
    [EMP_LABEL_BODY] = {.name = "label body", .text_size = EMP_TEXT_SM, .weight = EMP_WEIGHT_NORMAL},
    [EMP_LABEL_TITLE] = {.name = "label title", .text_size = EMP_TEXT_2XL, .weight = EMP_WEIGHT_BOLD},
    [EMP_LABEL_HEADING] = {.name = "label heading", .text_size = EMP_TEXT_LG, .weight = EMP_WEIGHT_SEMIBOLD},
    [EMP_LABEL_CAPTION] = {.name = "label caption", .text_size = EMP_TEXT_XS, .weight = EMP_WEIGHT_NORMAL},
    [EMP_LABEL_MUTED] = {.name = "label muted", .text_size = EMP_TEXT_SM, .weight = EMP_WEIGHT_NORMAL,
                         .text_color = EMP_MUTED_FOREGROUND},
};

enum { VARIANT_COUNT = sizeof(variant_styles) / sizeof(variant_styles[0]) };

static emp_result_t set_text(lv_obj_t *widget, const char *text)
{
    /* The app can give a part of the old text. LVGL releases the old text before it copies the new one. */
    char *copy = emp_component_copy_text(text);
    if (copy == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_label_set_text(widget, copy);
    const emp_result_t result = lv_label_get_text(widget) != NULL ? emp_accessibility_follow_text(widget, copy)
                                                                  : EMP_ERROR_OUT_OF_MEMORY;
    emp_free(copy);
    return result;
}

static emp_result_t set_up(lv_obj_t *widget, const emp_label_desc_t *desc)
{
    const emp_style_t *const styles[] = {&variant_styles[desc->variant]};
    label_t *label = emp_component_data(widget, &label_type);
    label->component.label = widget; /* emp_component_finish reads the name from it. */
    const emp_result_t result = emp_component_set_styles(widget, &label_type, styles, 1, desc->style);
    return result == EMP_OK ? set_text(widget, desc->text) : result;
}

lv_obj_t *emp_label_create(lv_obj_t *parent, const emp_label_desc_t *desc)
{
    const emp_label_desc_t used = desc != NULL ? *desc : (emp_label_desc_t){0};
    emp_result_t result = emp_component_check(&label_type, parent);
    if (result == EMP_OK) {
        result = emp_component_check_enum(&label_type, "variant", (uint32_t)used.variant, VARIANT_COUNT);
    }
    if (result != EMP_OK) {
        return emp_component_fail(result);
    }
    lv_obj_t *widget = emp_component_create(&label_type, parent);
    if (widget == NULL) {
        return NULL;
    }
    const emp_component_desc_t common = {.accessible_name = used.accessible_name, .user_data = used.user_data};
    return emp_component_finish(widget, &common, set_up(widget, &used));
}

emp_result_t emp_label_set_text(lv_obj_t *label, const char *text)
{
    return emp_component_data(label, &label_type) != NULL ? set_text(label, text) : emp_component_data_error();
}
