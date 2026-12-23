#include <emp_internal/style.h>

emp_result_t emp_style_describe(const lv_obj_t *widget, lv_part_t part, emp_style_fact_t *facts, size_t capacity,
                                size_t *count)
{
    (void)widget;
    (void)part;
    (void)facts;
    (void)capacity;
    *count = 0;
    return EMP_ERROR_NOT_SUPPORTED;
}
