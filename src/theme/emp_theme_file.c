/* Reads a theme file. theme_file_private.h describes the steps. */

#include "theme_file_private.h"

#include <empennage/limits.h>
#include <empennage/theme_file.h>

#include <stdio.h>
#include <string.h>

/* Changes the position of a byte into a line and a column. */
static void report(const char *text, const emp_json_failure_t *failure, emp_theme_error_t *error)
{
    uint32_t line = 1;
    size_t line_start = 0;
    for (size_t i = 0; i < failure->at; i++) {
        if (text[i] == '\n') {
            line++;
            line_start = i + 1U;
        }
    }
    error->line = line;
    error->column = (uint32_t)(failure->at - line_start) + 1U;
    (void)snprintf(error->message, sizeof(error->message), "%s", failure->message);
}

emp_result_t emp_theme_parse(const char *text, size_t length, emp_theme_t *theme, emp_theme_error_t *error)
{
    if (error != NULL) {
        *error = (emp_theme_error_t){0};
    }
    if (text == NULL || theme == NULL) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    /* Some Windows editors write this mark at the start of a UTF-8 file. They do not show it as a column. */
    static const char mark[] = "\xEF\xBB\xBF";
    const size_t mark_size = length >= 3U && memcmp(text, mark, 3) == 0 ? 3U : 0U;

    emp_theme_file_t file; /* The index sets the nodes that it uses. */
    file.text = text + mark_size;
    file.length = length - mark_size;
    file.failure = (emp_json_failure_t){0};
    emp_tokens_t tokens = {0};
    bool is_good = false;
    if (length > EMP_THEME_FILE_MAX) {
        (void)emp_json_fail(&file.failure, EMP_ERROR_LIMIT_REACHED, EMP_THEME_FILE_MAX - mark_size,
                            "The file is larger than 256 KB.");
    } else {
        is_good = emp_theme_file_index(&file) && emp_theme_file_values(&file, &tokens);
    }
    if (is_good) {
        theme->tokens = tokens;
    } else if (error != NULL) {
        report(file.text, &file.failure, error);
    }
    return file.failure.result;
}
