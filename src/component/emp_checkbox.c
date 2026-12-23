/* The checkbox component. toggle_private.h has its behavior. */

#include "toggle_private.h"

#include <empennage/checkbox.h>

static const emp_component_type_t checkbox_type = {
    .name = "checkbox",
    .role = EMP_ROLE_CHECKBOX,
    .focusable = true,
    .needs_name = true,
    .data_size = sizeof(emp_toggle_t),
    .create = lv_obj_create,
    .release = emp_toggle_release,
};

/* --- Styles --- */

static const emp_style_t off_style = {
    .name = "checkbox off",
    .radius = EMP_RADIUS_SM, .transition = EMP_TRANSITION_COLORS,
    .bg = EMP_TRANSPARENT, .border = 1, .border_color = EMP_INPUT,
    .hover = {.bg = EMP_ACCENT, .bg.mix = 5},
    .pressed = {.bg = EMP_ACCENT, .bg.mix = 15},
    .disabled = {.bg = EMP_TRANSPARENT, .border_color = EMP_INPUT, .border_color.opacity = 50},
};

static const emp_style_t on_style = {
    .name = "checkbox on",
    .flow = EMP_ROW, .justify = EMP_CENTER, .items = EMP_CENTER,
    .radius = EMP_RADIUS_SM, .transition = EMP_TRANSITION_COLORS,
    .bg = EMP_PRIMARY, .text_color = EMP_PRIMARY_FOREGROUND, .weight = EMP_WEIGHT_BOLD,
    .hover = {.bg = EMP_PRIMARY, .bg.mix = 15},
    .pressed = {.bg = EMP_PRIMARY, .bg.mix = 30},
    .disabled = {.bg = EMP_PRIMARY, .bg.opacity = 50},
};

/* The mark has the text fields of its box. */
static const emp_style_t mark_style = {.name = "checkbox mark"};

static const emp_style_t box_sizes[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "checkbox sm", .w = 4, .h = 4, .text_size = EMP_TEXT_XS},
    [EMP_SIZE_MD] = {.name = "checkbox md", .w = 5, .h = 5, .text_size = EMP_TEXT_SM},
    [EMP_SIZE_LG] = {.name = "checkbox lg", .w = 6, .h = 6, .text_size = EMP_TEXT_LG},
};

static const emp_toggle_look_t checkbox_look = {
    .off = {.box = &off_style},
    /* U+2713, a check mark. Inter has it. The symbols of LVGL have one size, thus they do not follow the display
     * scale. */
    .on = {.box = &on_style, .mark = &mark_style, .mark_text = "\xE2\x9C\x93"},
    .box_sizes = box_sizes,
};

/* --- Functions --- */

lv_obj_t *emp_checkbox_create(lv_obj_t *parent, const emp_checkbox_desc_t *desc)
{
    const emp_checkbox_desc_t used = desc != NULL ? *desc : (emp_checkbox_desc_t){0};
    const emp_toggle_desc_t toggle = {
        .text = used.text,
        .size = used.size,
        .on = used.checked,
        .on_change = used.on_change,
        .style = used.style,
        .box_style = used.box_style,
        .on_box_style = used.checked_box_style,
        .common = {
            .accessible_name = used.accessible_name,
            .user_data = used.user_data,
            .disabled = used.disabled,
        },
    };
    return emp_toggle_create(&checkbox_type, &checkbox_look, parent, &toggle);
}

emp_result_t emp_checkbox_set_checked(lv_obj_t *checkbox, bool checked)
{
    return emp_toggle_set(checkbox, &checkbox_type, checked);
}

bool emp_checkbox_is_checked(const lv_obj_t *checkbox)
{
    return emp_toggle_is_on(checkbox, &checkbox_type);
}
