#include <emp_internal/core.h>
#include <empennage/label.h>

lv_obj_t *emp_label_create(lv_obj_t *parent, const emp_label_desc_t *desc)
{
    (void)parent;
    (void)desc;
    emp_error_set(EMP_ERROR_NOT_SUPPORTED);
    return NULL;
}

emp_result_t emp_label_set_text(lv_obj_t *label, const char *text)
{
    (void)label;
    (void)text;
    return EMP_ERROR_NOT_SUPPORTED;
}
