/* The checkbox: the checks of toggle_checks.h for its public functions. */

#include "toggle_checks.h"

#include <empennage/checkbox.h>
#include <empennage/testkit.h>
#include <stddef.h>

static lv_obj_t *create(lv_obj_t *parent, const toggle_desc_t *desc)
{
    if (desc == NULL) {
        return emp_checkbox_create(parent, NULL);
    }
    return emp_checkbox_create(parent, &(emp_checkbox_desc_t){
                                       .text = desc->text,
                                       .size = desc->size,
                                       .checked = desc->on,
                                       .disabled = desc->disabled,
                                       .on_change = desc->on_change,
                                       .style = desc->style,
                                       .accessible_name = desc->accessible_name,
                                       .user_data = desc->user_data,
                                   });
}

int main(void)
{
    static const toggle_api_t api = {
        .image = "checkbox_changed",
        .role = EMP_ROLE_CHECKBOX,
        .create = create,
        .set = emp_checkbox_set_checked,
        .is_on = emp_checkbox_is_checked,
    };
    check_toggle(&api);
    check_toggle_input(&api);
    return emp_check_exit_code();
}
