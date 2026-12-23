/* Themes: a full set of values for the design tokens. */

#ifndef EMPENNAGE_THEME_H
#define EMPENNAGE_THEME_H

#include <empennage/core.h>
#include <empennage/tokens.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Example of a theme that changes two values of the dark theme:
 *
 *     static const emp_theme_t brand = {
 *         .name = "brand",
 *         .base = &emp_theme_dark,
 *         .tokens = {.color.primary = EMP_RGB(0x0F766E), .radius.md = 10},
 *     };
 */
typedef struct emp_theme {
    const char *name;             /* For log messages. It can be NULL. */
    const struct emp_theme *base; /* Supplies each value that is not set. NULL: emp_theme_light. */
    emp_tokens_t tokens;
} emp_theme_t;

extern const emp_theme_t emp_theme_light;
extern const emp_theme_t emp_theme_dark;

/* Changes the theme of all windows. The widgets stay the same. The function copies the values. emp_start sets
 * emp_theme_light.
 * Returns EMP_ERROR_INVALID_ARGUMENT if a value is wrong, and EMP_ERROR_LIMIT_REACHED if the theme has more than
 * EMP_THEME_BASES_MAX base themes, or if the base themes make a circle. The old theme then stays active. */
emp_result_t emp_theme_set(const emp_theme_t *theme);

/* Returns the values of the active theme. Each value is set. The pointer is valid until the next theme change.
 * Returns NULL before emp_start and on a different thread than the UI thread. */
const emp_tokens_t *emp_theme_tokens(void);

#ifdef __cplusplus
}
#endif

#endif
