#include <emp_internal/core.h>
#include <empennage/select.h>

lv_obj_t *emp_select_create(lv_obj_t *parent, const emp_select_desc_t *desc)
{
    (void)parent;
    (void)desc;
    emp_error_set(EMP_ERROR_NOT_SUPPORTED);
    return NULL;
}

emp_result_t emp_select_set_selected(lv_obj_t *select, uint32_t index)
{
    (void)select;
    (void)index;
    return EMP_ERROR_NOT_SUPPORTED;
}

uint32_t emp_select_selected(const lv_obj_t *select)
{
    (void)select;
    return EMP_NO_INDEX;
}
