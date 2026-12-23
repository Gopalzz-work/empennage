#include <emp_internal/core.h>
#include <empennage/switch.h>

lv_obj_t *emp_switch_create(lv_obj_t *parent, const emp_switch_desc_t *desc)
{
    (void)parent;
    (void)desc;
    emp_error_set(EMP_ERROR_NOT_SUPPORTED);
    return NULL;
}

emp_result_t emp_switch_set_on(lv_obj_t *switch_object, bool on)
{
    (void)switch_object;
    (void)on;
    return EMP_ERROR_NOT_SUPPORTED;
}

bool emp_switch_is_on(const lv_obj_t *switch_object)
{
    (void)switch_object;
    return false;
}
