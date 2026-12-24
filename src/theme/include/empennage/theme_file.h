/* Reads a theme file in the Design Tokens format 2025.10. */

#ifndef EMPENNAGE_THEME_FILE_H
#define EMPENNAGE_THEME_FILE_H

#include <empennage/core.h>
#include <empennage/theme.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The place and the reason of an error in a theme file. */
typedef struct emp_theme_error {
    uint32_t line;   /* The first line is 1. */
    uint32_t column; /* bytes. The first column is 1. */
    char message[128];
} emp_theme_error_t;

/* Reads the content of a theme file. It allocates no memory and does not change the active theme.
 * - theme->tokens receives the values of the file. The other values become 0. name and base do not change, thus the
 *   caller can set base first.
 * - After an error, theme does not change, and error receives the place. error can be NULL.
 * Each thread can call it, also before emp_start.
 * Returns EMP_ERROR_BAD_FORMAT for damaged content, a wrong value or a circular reference, EMP_ERROR_LIMIT_REACHED if
 * the file is above a limit of docs/theme-files.md, for example EMP_THEME_FILE_MAX, and EMP_ERROR_INVALID_ARGUMENT if
 * text or theme is NULL. */
emp_result_t emp_theme_parse(const char *text, size_t length, emp_theme_t *theme, emp_theme_error_t *error);

#ifdef __cplusplus
}
#endif

#endif
