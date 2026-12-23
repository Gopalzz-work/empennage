/* The styles of a component: its own styles first, then the style of the app. */

#include "component_private.h"

const emp_style_t emp_focus_ring = {
    .name = "focus ring",
    .focus = {.outline = 2, .outline_offset = 2, .outline_color = EMP_RING},
};

emp_result_t emp_component_set_styles(lv_obj_t *widget, const emp_component_type_t *type,
                                      const emp_style_t *const *styles, size_t count, const emp_style_t *app_style)
{
    emp_result_t result = type->focusable ? emp_style_apply(widget, &emp_focus_ring) : EMP_OK;
    for (size_t i = 0; i < count && result == EMP_OK; i++) {
        result = emp_style_apply(widget, styles[i]);
    }
    return result == EMP_OK && app_style != NULL ? emp_style_apply(widget, app_style) : result;
}
