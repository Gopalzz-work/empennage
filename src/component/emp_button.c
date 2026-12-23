#include <emp_internal/core.h>
#include <empennage/button.h>

lv_obj_t *emp_button_create(lv_obj_t *parent, const emp_button_desc_t *desc)
{
    (void)parent;
    (void)desc;
    emp_error_set(EMP_ERROR_NOT_SUPPORTED);
    return NULL;
}

emp_result_t emp_button_set_text(lv_obj_t *button, const char *text)
{
    (void)button;
    (void)text;
    return EMP_ERROR_NOT_SUPPORTED;
}
