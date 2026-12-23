/* A different program that uses the clipboard. It does not call SDL3. */

#ifndef EMP_TEST_OTHER_PROGRAM_H
#define EMP_TEST_OTHER_PROGRAM_H

#include <stdbool.h>
#include <stddef.h>

typedef enum other_content {
    OTHER_TEXT,         /* "Grüß €😀", a line end of the system, and "b" */
    OTHER_INVALID_TEXT, /* "a", invalid characters of the system, and "b" */
    OTHER_IMAGE,        /* an image without a text */
    OTHER_NOTHING       /* empties the clipboard */
} other_content_t;

/* Starts the other program. Call it before emp_start. Returns NULL, or the reason to skip the test: the program must not
 * change the clipboard of the user. */
const char *other_program_start(void);

/* Puts the content on the clipboard. Returns false after an error. */
bool other_program_write(other_content_t content);

/* Copies the text of the clipboard as UTF-8, with the line ends of the system. Returns false if there is no text. */
bool other_program_read(char *buffer, size_t size);

/* The text that an app gets for OTHER_INVALID_TEXT */
extern const char *const other_program_repaired_text;

/* The line end of the system */
extern const char *const other_program_line_end;

void other_program_stop(void);

#endif
