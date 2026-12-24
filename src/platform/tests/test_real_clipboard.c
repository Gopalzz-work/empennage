/* An app exchanges text with a different program through the clipboard of the system. */

#include "other_program.h"
#include "real_window.h"

#include <empennage/clipboard.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>

#include <stdio.h>
#include <string.h>

#define SPECIAL_TEXT "Gr\xC3\xBC\xC3\x9F \xE2\x82\xAC\xF0\x9F\x98\x80"

/* Reads the text as an app does it: first the length, then the text. */
static bool app_reads(const char *expected)
{
    char buffer[64];
    size_t length = 0;
    return emp_clipboard_text(NULL, 0, &length) == EMP_OK && length == strlen(expected) && length < sizeof(buffer) &&
           emp_clipboard_text(buffer, length + 1U, &length) == EMP_OK && strcmp(buffer, expected) == 0;
}

/* The other program changes the clipboard, and the app gets the expected text. On X11 and Wayland, SDL3 learns about the
 * new content from an event. It can come late if the computer is busy. */
static bool app_gets(other_content_t content, const char *expected)
{
    enum { TRIES_MAX = 100, TRY_TIME = 20 /* milliseconds */, STABLE_TIME = 200 /* milliseconds */ };
    bool is_correct = false;
    const bool written = other_program_write(content);
    for (int i = 0; i < TRIES_MAX && written && !is_correct; i++) {
        emp_test_run_window(TRY_TIME);
        is_correct = app_reads(expected);
    }
    emp_test_run_window(STABLE_TIME);
    return is_correct && app_reads(expected);
}

static void check_exchange(void)
{
    char buffer[64] = "";
    char expected[64] = "";
    emp_check(app_gets(OTHER_NOTHING, ""), "an empty clipboard has no text");
    emp_check(app_gets(OTHER_TEXT, SPECIAL_TEXT "\nb"), "the app gets the text of the other program");
    emp_check(app_gets(OTHER_INVALID_TEXT, other_program_repaired_text), "the app gets no invalid UTF-8");
    emp_check(app_gets(OTHER_IMAGE, ""), "an image has no text");

    emp_check(emp_clipboard_set_text(SPECIAL_TEXT "\nb") == EMP_OK && app_reads(SPECIAL_TEXT "\nb"),
              "the app can read its own text");
    const int length = snprintf(expected, sizeof(expected), SPECIAL_TEXT "%sb", other_program_line_end);
    emp_check(length > 0 && other_program_read(buffer, sizeof(buffer)) && strcmp(buffer, expected) == 0,
              "the other program gets the text of the app");
    emp_check(emp_clipboard_set_text("") == EMP_OK && app_reads("") && !other_program_read(buffer, sizeof(buffer)),
              "an empty text empties the clipboard");
    emp_test_run_window(50);
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    const char *reason = other_program_start();
    if (reason != NULL) {
        emp_check_skip(reason);
        return emp_check_exit_code();
    }
    emp_window_t *window = NULL;
    emp_test_start_window_app();
    emp_check(emp_window_open(&(emp_window_desc_t){.title = "Empennage clipboard test", .width = 320, .height = 240},
                              &window) == EMP_OK,
              "a window opens");
    check_exchange();
    emp_check(emp_stop() == EMP_OK, "the app stops");
    other_program_stop();
    return emp_check_exit_code();
}
