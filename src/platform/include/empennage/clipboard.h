/* The text clipboard of the system. */

#ifndef EMPENNAGE_CLIPBOARD_H
#define EMPENNAGE_CLIPBOARD_H

#include <empennage/core.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The text can come from a different program or go to one. Thus both functions change it:
 * - Invalid UTF-8 bytes and control characters are skipped, but a tab stays.
 * - Each line end is one line feed. On Windows, other programs get the line ends of Windows. */

/* Puts UTF-8 text on the clipboard. The function copies the text. An empty text empties the clipboard. */
emp_result_t emp_clipboard_set_text(const char *text);

/* Copies the clipboard text to buffer, with a terminator. length receives the number of bytes without the terminator.
 * If size is too small, the function returns EMP_ERROR_LIMIT_REACHED, sets length and writes an empty text. To get only
 * the length, use NULL and 0. The buffer then needs length + 1 bytes. A different program can change the clipboard between
 * the two calls.
 * If the clipboard is empty or has only an image, length is 0 and the result is EMP_OK. Returns EMP_ERROR_SYSTEM if the
 * system reports an error. */
emp_result_t emp_clipboard_text(char *buffer, size_t size, size_t *length);

#ifdef __cplusplus
}
#endif

#endif
