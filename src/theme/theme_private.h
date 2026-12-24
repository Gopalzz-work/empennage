/* The parts of the theme module that its sources share. */

#ifndef EMP_THEME_PRIVATE_H
#define EMP_THEME_PRIVATE_H

#include <empennage/theme.h>
#include <stdbool.h>
#include <stddef.h>

/* The name for a log message. It is never NULL. */
const char *emp_theme_name(const emp_theme_t *theme);

/* Checks the values that the theme sets, but not those of its base themes. Returns EMP_ERROR_INVALID_ARGUMENT for a
 * wrong value, and names the value in the log. */
emp_result_t emp_theme_check(const emp_theme_t *theme);

/* The place of a number in emp_tokens_t, and its limits. */
typedef struct emp_theme_number {
    size_t offset;
    float minimum;
    float maximum;
} emp_theme_number_t;

/* Finds a number by the name that the log messages use, for example "text.base.size". */
bool emp_theme_find_number(const char *name, emp_theme_number_t *number);

/* Finds a color by its name, for example "color.card_foreground". offset is its place in emp_tokens_t. */
bool emp_theme_find_color(const char *name, size_t *offset);

/* Gives each value that is not set in tokens the value of base. */
void emp_theme_fill(emp_tokens_t *tokens, const emp_tokens_t *base);

/* --- emp_theme_screen.c: the background and the text color of the windows --- */

emp_result_t emp_theme_screen_start(void);
void emp_theme_screen_stop(void);

/* Changes the colors. The caller then reports the change to LVGL. */
emp_result_t emp_theme_screen_set(const emp_color_tokens_t *colors);

#endif
