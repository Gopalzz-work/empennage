/* The text clipboard. The window system supplies the clipboard: SDL3, or the memory of a windowless app. */

#include "window_private.h"

#include <emp_internal/core.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <empennage/clipboard.h>

#include <stddef.h>

/* Returns the character at the start of text and moves text behind it. Writes the bytes as emp_next_character does.
 * Changes each line end into a line feed. Returns 0 for a character that the clipboard does not accept. */
static uint32_t next_clean_character(const uint8_t **text, uint32_t *bytes)
{
    const uint32_t character = emp_next_character(text, bytes);
    if (character == '\r') {
        *text += **text == (uint8_t)'\n' ? 1 : 0;
        *bytes = '\n';
        return '\n';
    }
    const bool accepted = character == '\t' || character == '\n' || !emp_is_control_character(character);
    return accepted ? character : 0U;
}

emp_result_t emp_copy_clipboard_text(const char *text, char *buffer, size_t size, size_t *length)
{
    const uint8_t *position = (const uint8_t *)text;
    size_t used = 0;
    while (*position != 0U) {
        uint32_t bytes = 0;
        if (next_clean_character(&position, &bytes) == 0U) {
            continue;
        }
        for (; bytes != 0U; bytes >>= 8U) { /* 4 bytes or fewer */
            if (used < size) {
                buffer[used] = (char)(uint8_t)(bytes & 0xFFU);
            }
            used++;
        }
    }
    *length = used;
    if (size == 0U) {
        return EMP_OK; /* The caller asks only for the length. */
    }
    buffer[used < size ? used : 0U] = '\0';
    return used < size ? EMP_OK : EMP_ERROR_LIMIT_REACHED;
}

emp_result_t emp_clipboard_set_text(const char *text)
{
    const emp_result_t check = emp_check_ui_call();
    if (check != EMP_OK) {
        return check;
    }
    if (text == NULL) {
        emp_log(EMP_LOG_ERROR, "emp_clipboard_set_text needs a text, not NULL.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    size_t length = 0;
    (void)emp_copy_clipboard_text(text, NULL, 0, &length); /* It cannot fail without a buffer. */
    char *copy = emp_alloc(length + 1U);
    if (copy == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    emp_result_t result = emp_copy_clipboard_text(text, copy, length + 1U, &length);
    if (result == EMP_OK) {
        result = emp_platform_window_system()->set_clipboard(copy);
    }
    emp_free(copy);
    return result;
}

emp_result_t emp_clipboard_text(char *buffer, size_t size, size_t *length)
{
    size_t unused = 0;
    size_t *used_length = length != NULL ? length : &unused;
    *used_length = 0;
    if (buffer != NULL && size > 0U) {
        buffer[0] = '\0';
    }
    const emp_result_t check = emp_check_ui_call();
    if (check != EMP_OK) {
        return check;
    }
    if (buffer == NULL && size > 0U) {
        emp_log(EMP_LOG_ERROR, "emp_clipboard_text has a size, but no buffer.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return emp_platform_window_system()->read_clipboard(buffer, size, used_length);
}
