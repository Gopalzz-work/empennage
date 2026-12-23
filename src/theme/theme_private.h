/* The parts of the theme module that its sources share. */

#ifndef EMP_THEME_PRIVATE_H
#define EMP_THEME_PRIVATE_H

#include <empennage/theme.h>

/* The name for a log message. It is never NULL. */
const char *emp_theme_name(const emp_theme_t *theme);

/* Checks the values that the theme sets, but not those of its base themes. Returns EMP_ERROR_INVALID_ARGUMENT for a
 * wrong value, and names the value in the log. */
emp_result_t emp_theme_check(const emp_theme_t *theme);

/* Gives each value that is not set in tokens the value of base. */
void emp_theme_fill(emp_tokens_t *tokens, const emp_tokens_t *base);

#endif
