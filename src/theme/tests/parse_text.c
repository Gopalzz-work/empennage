#include "parse_text.h"

#include <empennage/testkit.h>
#include <stdlib.h>
#include <string.h>

emp_result_t emp_test_parse(const char *text, size_t length, emp_theme_t *theme, emp_theme_error_t *error)
{
    char *copy = malloc(length > 0U ? length : 1U);
    if (copy == NULL) {
        emp_check(false, "the test has memory for the text");
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    (void)memcpy(copy, text, length);
    const emp_result_t result = emp_theme_parse(copy, length, theme, error);
    free(copy);
    return result;
}
