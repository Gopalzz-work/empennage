/* Golden images of each variant, state and size of the button, in both themes. */

#include "state_table.h"

#include <empennage/button.h>
#include <empennage/testkit.h>

static const char *const variants[] = {
    [EMP_BUTTON_PRIMARY] = "primary", [EMP_BUTTON_SECONDARY] = "secondary", [EMP_BUTTON_OUTLINE] = "outline",
    [EMP_BUTTON_GHOST] = "ghost",     [EMP_BUTTON_DANGER] = "danger",
};

static lv_obj_t *create(lv_obj_t *parent, size_t row, emp_size_t size, bool disabled)
{
    return emp_button_create(parent, &(emp_button_desc_t){
                                         .text = "Button",
                                         .variant = (emp_button_variant_t)row,
                                         .size = size,
                                         .disabled = disabled,
                                     });
}

int main(void)
{
    check_state_table(&(state_table_t){
        .name = "button",
        .rows = variants,
        .row_count = sizeof(variants) / sizeof(variants[0]),
        .column_width = 100,
        .row_height = 56,
        .create = create,
    });
    return emp_check_exit_code();
}
