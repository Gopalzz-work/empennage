#include <emp_internal/style.h>
#include <emp_internal/theme.h>
#include <empennage/theme.h>

#include <stddef.h>

static const emp_tokens_t *active_tokens;

emp_result_t emp_theme_start(const emp_config_t *config)
{
    (void)config;
    active_tokens = &emp_theme_light.tokens;
    return emp_style_set_tokens(active_tokens);
}

void emp_theme_stop(void)
{
    active_tokens = NULL;
}

emp_result_t emp_theme_set(const emp_theme_t *theme)
{
    (void)theme;
    return EMP_ERROR_NOT_SUPPORTED;
}

const emp_tokens_t *emp_theme_tokens(void)
{
    return active_tokens;
}
