/* The styles of a component: its own styles first, then the style of the app. */

#include "component_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/style.h>

const emp_style_t emp_focus_ring = {
    .name = "focus ring",
    .focus = {.outline = 2, .outline_offset = 2, .outline_color = EMP_RING},
};

emp_result_t emp_component_set_styles(lv_obj_t *widget, const emp_component_type_t *type,
                                      const emp_style_t *const *styles, size_t count, const emp_style_t *app_style)
{
    const emp_style_t *list[EMP_STYLES_MAX];
    const bool is_valid = count <= EMP_STYLES_MAX - 2U;
    emp_assert(is_valid, "The focus ring, the styles of the component and the style of the app have a place.");
    if (!is_valid) {
        return EMP_ERROR_LIMIT_REACHED;
    }
    size_t list_count = 0;
    if (type->focusable) {
        list[list_count] = &emp_focus_ring;
        list_count++;
    }
    for (size_t i = 0; i < count; i++) {
        list[list_count] = styles[i];
        list_count++;
    }
    if (app_style != NULL) {
        list[list_count] = app_style;
        list_count++;
    }
    return emp_style_apply_list(widget, list, list_count);
}
