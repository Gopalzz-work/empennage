/* Start and stop of the theme module, and the LVGL theme of a window. */

#ifndef EMP_INTERNAL_THEME_H
#define EMP_INTERNAL_THEME_H

#include <empennage/core.h>
#include <lvgl.h>

/* Sets emp_theme_light. Only emp_start calls it. */
emp_result_t emp_theme_start(const emp_config_t *config);

/* After this call, emp_theme_tokens returns NULL. No display exists at this time. */
void emp_theme_stop(void);

/* Gives each screen of the display the background and the text color of the active theme, also each later screen. It
 * adds an LVGL theme above the theme that the display has. The platform module calls it for each new window. */
void emp_theme_setup_display(lv_display_t *display);

#endif
