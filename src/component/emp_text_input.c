#include <emp_internal/core.h>
#include <empennage/text_input.h>

lv_obj_t *emp_text_input_create(lv_obj_t *parent, const emp_text_input_desc_t *desc)
{
    (void)parent;
    (void)desc;
    emp_error_set(EMP_ERROR_NOT_SUPPORTED);
    return NULL;
}

emp_result_t emp_text_input_set_text(lv_obj_t *input, const char *text)
{
    (void)input;
    (void)text;
    return EMP_ERROR_NOT_SUPPORTED;
}

const char *emp_text_input_text(const lv_obj_t *input)
{
    (void)input;
    return "";
}

emp_result_t emp_text_input_set_error(lv_obj_t *input, bool error)
{
    (void)input;
    (void)error;
    return EMP_ERROR_NOT_SUPPORTED;
}
