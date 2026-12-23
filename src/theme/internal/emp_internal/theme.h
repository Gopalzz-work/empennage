/* Start and stop of the theme module. */

#ifndef EMP_INTERNAL_THEME_H
#define EMP_INTERNAL_THEME_H

#include <empennage/core.h>

/* Sets emp_theme_light. Only emp_start calls it. */
emp_result_t emp_theme_start(const emp_config_t *config);

/* After this call, emp_theme_tokens returns NULL. */
void emp_theme_stop(void);

#endif
