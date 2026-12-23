/* Tools for app developers. The separate library empennage::devtools has them, and a release build can leave it out. */

#ifndef EMPENNAGE_DEVTOOLS_H
#define EMPENNAGE_DEVTOOLS_H

#include <empennage/core.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Starts the inspector for all windows until emp_stop. The key opens and closes it. key is a value of lv_key_t or
 * emp_key_t, and 0 is EMP_KEY_F12. While the inspector is open, a click selects a widget and does not reach the app. */
emp_result_t emp_inspector_start(uint32_t key);

/* Stops the inspector and removes its overlay. */
emp_result_t emp_inspector_stop(void);

/* Reads a theme file and sets the theme. Then it reads the file again after each change, until emp_theme_unwatch or
 * emp_stop. A value that the file does not have comes from the theme that was active before.
 * Returns the error of the first read. After an error in a later version of the file, the old theme stays active and
 * the log contains the file, the line and the column. */
emp_result_t emp_theme_watch(const char *path);

/* Stops the watch. The theme stays active. */
emp_result_t emp_theme_unwatch(void);

#ifdef __cplusplus
}
#endif

#endif
