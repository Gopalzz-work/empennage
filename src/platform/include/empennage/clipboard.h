/* The text clipboard of the system. */

#ifndef EMPENNAGE_CLIPBOARD_H
#define EMPENNAGE_CLIPBOARD_H

#include <empennage/core.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Puts UTF-8 text on the clipboard. The function copies the text. */
emp_result_t emp_clipboard_set_text(const char *text);

/* Copies the clipboard text to buffer, with a terminator. length receives the number of bytes without the terminator.
 * If size is too small, the function returns EMP_ERROR_LIMIT_REACHED, sets length and writes an empty text. To get only
 * the length, use NULL and 0. If the clipboard has no text, length is 0 and the result is EMP_OK. */
emp_result_t emp_clipboard_text(char *buffer, size_t size, size_t *length);

#ifdef __cplusplus
}
#endif

#endif
