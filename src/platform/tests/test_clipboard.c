/* An app writes text to the clipboard and reads it again. The clipboard of a windowless app is in memory. */

#include <empennage/clipboard.h>
#include <empennage/testkit.h>

#include <string.h>

/* Reads the text as an app does it: first the length, then the text. */
static bool has_text(const char *expected)
{
    char buffer[64];
    size_t length = SIZE_MAX;
    (void)memset(buffer, 'x', sizeof(buffer));
    if (emp_clipboard_text(NULL, 0, &length) != EMP_OK || length != strlen(expected)) {
        return false;
    }
    size_t second_length = SIZE_MAX;
    return emp_clipboard_text(buffer, length + 1U, &second_length) == EMP_OK && second_length == length &&
           strcmp(buffer, expected) == 0 && buffer[length + 1U] == 'x';
}

static void check_text(void)
{
    char text[] = "Gr\xC3\xBC\xC3\x9F" "e \xE2\x82\xAC \xF0\x9F\x98\x80";
    emp_check(has_text(""), "the clipboard is empty at the start");
    emp_check(emp_clipboard_set_text(text) == EMP_OK, "the app writes a text");
    text[0] = 'X';
    emp_check(has_text("Gr\xC3\xBC\xC3\x9F" "e \xE2\x82\xAC \xF0\x9F\x98\x80"), "the clipboard has a copy of the text");
    emp_check(emp_clipboard_set_text("second") == EMP_OK && has_text("second"), "a new text replaces the old one");
    emp_check(emp_clipboard_text(NULL, 0, NULL) == EMP_OK, "the length is optional");
    emp_check(emp_clipboard_set_text("") == EMP_OK && has_text(""), "an empty text empties the clipboard");
}

static void check_small_buffer(void)
{
    char buffer[8] = "old";
    size_t length = 0;
    emp_check(emp_clipboard_set_text("ab\xF0\x9F\x98\x80") == EMP_OK, "the app writes a text with 6 bytes");
    for (size_t size = 1; size <= 6U; size++) {
        buffer[0] = 'x';
        length = 0;
        emp_check(emp_clipboard_text(buffer, size, &length) == EMP_ERROR_LIMIT_REACHED && length == 6U &&
                      buffer[0] == '\0',
                  "a small buffer gets no part of the text");
    }
    emp_check(emp_clipboard_text(buffer, 7, &length) == EMP_OK && length == 6U &&
                  strcmp(buffer, "ab\xF0\x9F\x98\x80") == 0,
              "the text needs its length and the terminator");
}

static void check_invalid_text(void)
{
    emp_check(emp_clipboard_set_text("a\xFF" "b\xE2\x82" "c\xED\xA0\x80" "d\xC0\xAF" "e\xF0\x9F\x98") == EMP_OK &&
                  has_text("abcde"),
              "invalid bytes are skipped");
    emp_check(emp_clipboard_set_text("a\r\nb\rc\n\r\nd") == EMP_OK && has_text("a\nb\nc\n\nd"),
              "each line end is one line feed");
    emp_check(emp_clipboard_set_text("a\tb\x01" "c\x7F" "d\xC2\x80" "e") == EMP_OK && has_text("a\tbcde"),
              "only the tab stays of the other control characters");
    emp_check(emp_clipboard_set_text("\xFF\xFE") == EMP_OK && has_text(""), "a text without valid bytes is empty");
}

static void check_errors(void)
{
    char buffer[4] = "old";
    size_t length = 5;
    emp_check(emp_clipboard_set_text("ab") == EMP_OK, "the app writes a text");
    emp_check(emp_clipboard_set_text(NULL) == EMP_ERROR_INVALID_ARGUMENT && has_text("ab"), "a missing text is an error");
    emp_check(emp_clipboard_text(NULL, 4, &length) == EMP_ERROR_INVALID_ARGUMENT && length == 0U,
              "a size without a buffer is an error");
    emp_check(emp_clipboard_text(buffer, 0, &length) == EMP_OK && length == 2U && buffer[0] == 'o',
              "a buffer without a size stays as it is");
}

int main(void)
{
    size_t length = 5;
    emp_check(emp_clipboard_set_text("a") == EMP_ERROR_NOT_STARTED &&
                  emp_clipboard_text(NULL, 0, &length) == EMP_ERROR_NOT_STARTED && length == 0U,
              "the clipboard needs emp_start");
    for (int i = 0; i < 2; i++) { /* The second app must not see the text of the first one. */
        emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
        check_text();
        check_small_buffer();
        check_invalid_text();
        check_errors();
        emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    }
    return emp_check_exit_code();
}
