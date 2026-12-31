/* The box component: a plain LVGL widget that only arranges its children. */

#include "component_private.h"

#include <empennage/box.h>

static const emp_component_type_t box_type = {
    .name = "box",
    .role = EMP_ROLE_NONE,
    .data_size = sizeof(emp_component_t),
    .create = lv_obj_create,
};

/* Without it, a box has the fixed size of an LVGL widget. */
static const emp_style_t base_style = {.name = "box", .w = EMP_FIT, .h = EMP_FIT};

static emp_result_t set_up(lv_obj_t *widget, const emp_box_desc_t *desc)
{
    const emp_style_t *const styles[] = {&base_style};
    lv_obj_set_clickable(widget, false);
    const emp_result_t result = emp_component_show_child_rings(widget);
    return result == EMP_OK ? emp_component_set_styles(widget, &box_type, styles, 1, desc->style) : result;
}

lv_obj_t *emp_box_create(lv_obj_t *parent, const emp_box_desc_t *desc)
{
    const emp_box_desc_t used = desc != NULL ? *desc : (emp_box_desc_t){0};
    const emp_result_t result = emp_component_check(&box_type, parent);
    if (result != EMP_OK) {
        return emp_component_fail(result);
    }
    lv_obj_t *widget = emp_component_create(&box_type, parent);
    if (widget == NULL) {
        return NULL;
    }
    const emp_component_desc_t common = {.accessible_name = used.accessible_name, .user_data = used.user_data};
    return emp_component_finish(widget, &common, set_up(widget, &used));
}
