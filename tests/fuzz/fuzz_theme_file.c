/* The theme file reader gets random text. It must not read outside of the text, hang, or change the theme after an error. */

#include <empennage/theme_file.h>
#include <stdlib.h>
#include <string.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size);

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    static const emp_theme_t old_theme = {.name = "old", .tokens.spacing = 7, .tokens.font.sans = "Old"};
    emp_theme_t theme = old_theme;
    emp_theme_error_t error = {0};
    const emp_result_t result = emp_theme_parse((const char *)data, size, &theme, &error);
    const bool has_place = error.line >= 1U && error.column >= 1U && error.message[0] != '\0';
    if (result != EMP_OK && (!has_place || memcmp(&theme, &old_theme, sizeof(theme)) != 0)) {
        abort();
    }
    return 0;
}
