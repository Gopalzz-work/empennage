/* Golden images of the slider in each state and size, in both themes. The rows are the positions of the knob. */

#include "state_table.h"

#include <empennage/slider.h>
#include <empennage/testkit.h>

static const char *const rows[] = {"min", "middle", "max"};

static const double values[] = {0, 5, 10};

static lv_obj_t *create(lv_obj_t *parent, size_t row, emp_size_t size, bool disabled)
{
    static const emp_style_t style = {.w = 20};
    return emp_slider_create(parent, &(emp_slider_desc_t){
                                         .max = 10,
                                         .value = values[row],
                                         .size = size,
                                         .disabled = disabled,
                                         .style = &style,
                                         .accessible_name = "Slider",
                                     });
}

int main(void)
{
    check_state_table(&(state_table_t){
        .name = "slider",
        .rows = rows,
        .row_count = sizeof(rows) / sizeof(rows[0]),
        .column_width = 100,
        .row_height = 40,
        .create = create,
    });
    return emp_check_exit_code();
}
