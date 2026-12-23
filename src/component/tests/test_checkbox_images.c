/* Golden images of the checkbox in each value, state and size, in both themes. */

#include "state_table.h"

#include <empennage/checkbox.h>
#include <empennage/testkit.h>

static const char *const rows[] = {"off", "on", "off, no text", "on, no text"};

static lv_obj_t *create(lv_obj_t *parent, size_t row, emp_size_t size, bool disabled)
{
    return emp_checkbox_create(parent, &(emp_checkbox_desc_t){
                                       .text = row < 2U ? "Lights" : NULL,
                                       .accessible_name = "Lights",
                                       .size = size,
                                       .checked = row % 2U == 1U,
                                       .disabled = disabled,
                                   });
}

int main(void)
{
    check_state_table(&(state_table_t){
        .name = "checkbox",
        .rows = rows,
        .row_count = sizeof(rows) / sizeof(rows[0]),
        .column_width = 116,
        .row_height = 48,
        .create = create,
    });
    return emp_check_exit_code();
}
