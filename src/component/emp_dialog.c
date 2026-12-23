#include <emp_internal/core.h>
#include <empennage/dialog.h>

lv_obj_t *emp_dialog_create(lv_obj_t *parent, const emp_dialog_desc_t *desc)
{
    (void)parent;
    (void)desc;
    emp_error_set(EMP_ERROR_NOT_SUPPORTED);
    return NULL;
}

lv_obj_t *emp_dialog_content(const lv_obj_t *dialog)
{
    (void)dialog;
    return NULL;
}

emp_result_t emp_dialog_close(lv_obj_t *dialog)
{
    (void)dialog;
    return EMP_ERROR_NOT_SUPPORTED;
}
