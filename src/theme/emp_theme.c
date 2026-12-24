/* The active theme. */

#include "theme_private.h"

#include <emp_internal/core.h>
#include <emp_internal/log.h>
#include <emp_internal/style.h>
#include <emp_internal/theme.h>
#include <empennage/limits.h>
#include <empennage/theme.h>

#include <stdbool.h>
#include <stddef.h>

static emp_tokens_t active_tokens;

/* Joins the theme with its base themes. tokens must have no values. */
static emp_result_t join(const emp_theme_t *theme, emp_tokens_t *tokens)
{
    const emp_theme_t *current = theme;
    for (size_t i = 0; i <= EMP_THEME_BASES_MAX && current != NULL; i++) {
        const emp_result_t result = emp_theme_check(current);
        if (result != EMP_OK) {
            return result;
        }
        emp_theme_fill(tokens, &current->tokens);
        current = current->base;
    }
    if (current != NULL) {
        emp_log(EMP_LOG_ERROR, "The theme \"%s\" has more than %d base themes, or its base themes make a circle.",
                emp_theme_name(theme), (int)EMP_THEME_BASES_MAX);
        return EMP_ERROR_LIMIT_REACHED;
    }
    emp_theme_fill(tokens, &emp_theme_light.tokens);
    return EMP_OK;
}

static emp_result_t activate(const emp_theme_t *theme)
{
    emp_tokens_t tokens = {0};
    emp_result_t result = join(theme, &tokens);
    if (result == EMP_OK) {
        result = emp_theme_screen_set(&tokens.color);
    }
    if (result == EMP_OK) {
        result = emp_style_set_tokens(&tokens); /* It also reports the new colors of the screens to LVGL. */
    }
    if (result == EMP_OK) {
        active_tokens = tokens;
    }
    return result;
}

emp_result_t emp_theme_start(const emp_config_t *config)
{
    (void)config;
    emp_result_t result = emp_theme_screen_start();
    if (result != EMP_OK) {
        return result;
    }
    result = activate(&emp_theme_light);
    if (result != EMP_OK) {
        emp_theme_screen_stop();
    }
    return result;
}

void emp_theme_stop(void)
{
    emp_theme_screen_stop();
}

emp_result_t emp_theme_set(const emp_theme_t *theme)
{
    const emp_result_t result = emp_check_ui_call();
    if (result != EMP_OK) {
        return result;
    }
    if (theme == NULL) {
        emp_log(EMP_LOG_ERROR, "emp_theme_set needs a theme, not NULL.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return activate(theme);
}

const emp_tokens_t *emp_theme_tokens(void)
{
    return emp_check_ui_call() == EMP_OK ? &active_tokens : NULL;
}
