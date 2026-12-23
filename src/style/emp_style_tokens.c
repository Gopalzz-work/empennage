#include <emp_internal/style.h>

/* No style uses the tokens yet, thus this is not an error. emp_start needs a success. */
emp_result_t emp_style_set_tokens(const emp_tokens_t *tokens)
{
    (void)tokens;
    return EMP_OK;
}

emp_result_t emp_color_resolve(emp_color_t color, lv_color32_t *value)
{
    (void)color;
    *value = (lv_color32_t){0};
    return EMP_ERROR_NOT_SUPPORTED;
}
