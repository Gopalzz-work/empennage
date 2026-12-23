/* Reads a theme file from a text, for the tests of the reader. */

#ifndef EMP_TEST_PARSE_TEXT_H
#define EMP_TEST_PARSE_TEXT_H

#include <empennage/theme_file.h>
#include <stddef.h>

/* Gives emp_theme_parse a copy of the text without a terminator and without free bytes around it. Thus the address
 * sanitizer finds each read after the end. */
emp_result_t emp_test_parse(const char *text, size_t length, emp_theme_t *theme, emp_theme_error_t *error);

#endif
