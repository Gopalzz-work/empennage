#include <empennage/component.h>

emp_result_t emp_accessibility_set(lv_obj_t *widget, emp_role_t role, const char *name)
{
    (void)widget;
    (void)role;
    (void)name;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_role_t emp_accessibility_role(const lv_obj_t *widget)
{
    (void)widget;
    return EMP_ROLE_NONE;
}

const char *emp_accessibility_name(const lv_obj_t *widget)
{
    (void)widget;
    return "";
}
