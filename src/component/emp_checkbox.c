#include <emp_internal/core.h>
#include <empennage/checkbox.h>

lv_obj_t *emp_checkbox_create(lv_obj_t *parent, const emp_checkbox_desc_t *desc)
{
    (void)parent;
    (void)desc;
    emp_error_set(EMP_ERROR_NOT_SUPPORTED);
    return NULL;
}

emp_result_t emp_checkbox_set_checked(lv_obj_t *checkbox, bool checked)
{
    (void)checkbox;
    (void)checked;
    return EMP_ERROR_NOT_SUPPORTED;
}

bool emp_checkbox_is_checked(const lv_obj_t *checkbox)
{
    (void)checkbox;
    return false;
}
