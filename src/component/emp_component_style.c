/* The styles of a component: its own styles first, then the style of the app. */

#include "component_private.h"

#include <emp_internal/assert.h>
#include <emp_internal/style.h>
#include <empennage/display.h>
#include <math.h>

const emp_style_t emp_focus_ring = {
    .name = "focus ring",
    .focus = {.outline = 2, .outline_offset = 2, .outline_color = EMP_RING},
};

/* The ring has 2 logical pixels and a distance of 2 from its widget. LVGL also sends the event after a change of the
 * display scale. */
static void add_ring_space(lv_event_t *event)
{
    const lv_display_t *display = lv_obj_get_display(lv_event_get_current_target_obj(event));
    lv_event_set_ext_draw_size(event, (int32_t)ceilf(4.0f * emp_display_scale(display)));
}

emp_result_t emp_component_show_child_rings(lv_obj_t *widget)
{
    if (lv_obj_add_event_cb(widget, add_ring_space, LV_EVENT_REFR_EXT_DRAW_SIZE, NULL) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_set_overflow_visible(widget, true);
    lv_obj_refresh_ext_draw_size(widget);
    return EMP_OK;
}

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
