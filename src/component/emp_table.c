#include <emp_internal/core.h>
#include <empennage/table.h>

lv_obj_t *emp_table_create(lv_obj_t *parent, const emp_table_desc_t *desc)
{
    (void)parent;
    (void)desc;
    emp_error_set(EMP_ERROR_NOT_SUPPORTED);
    return NULL;
}

emp_result_t emp_table_update(lv_obj_t *table, uint32_t row_count)
{
    (void)table;
    (void)row_count;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_table_set_selected(lv_obj_t *table, uint32_t row)
{
    (void)table;
    (void)row;
    return EMP_ERROR_NOT_SUPPORTED;
}

uint32_t emp_table_selected(const lv_obj_t *table)
{
    (void)table;
    return EMP_NO_INDEX;
}
