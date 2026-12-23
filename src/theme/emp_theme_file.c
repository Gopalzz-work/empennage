#include <empennage/theme_file.h>

emp_result_t emp_theme_parse(const char *text, size_t length, emp_theme_t *theme, emp_theme_error_t *error)
{
    (void)text;
    (void)length;
    (void)theme;
    if (error != NULL) {
        *error = (emp_theme_error_t){0};
    }
    return EMP_ERROR_NOT_SUPPORTED;
}
