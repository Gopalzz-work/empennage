#include <empennage/clipboard.h>

emp_result_t emp_clipboard_set_text(const char *text)
{
    (void)text;
    return EMP_ERROR_NOT_SUPPORTED;
}

emp_result_t emp_clipboard_text(char *buffer, size_t size, size_t *length)
{
    if (buffer != NULL && size > 0U) {
        buffer[0] = '\0';
    }
    if (length != NULL) {
        *length = 0;
    }
    return EMP_ERROR_NOT_SUPPORTED;
}
