/* Tools for app developers. The separate library empennage::devtools has them, and a release build can leave it out. */

#ifndef EMPENNAGE_DEVTOOLS_H
#define EMPENNAGE_DEVTOOLS_H

#include <empennage/core.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Starts the inspector for all windows until emp_stop. The key opens and closes it, and the app does not get the key.
 * key is a value of lv_key_t or emp_key_t, and 0 is EMP_KEY_F12. A second call only changes the key.
 *
 * The inspector is open in one window at a time. While it is open, the app does not get the mouse, the wheel and the
 * fingers of this window, thus the hover state stays as it was. The app still gets all other keys.
 * - A click selects the widget at this position. One more click on it selects its parent. For the text of a button or of
 *   a different widget that the keyboard can reach, the first click selects that widget.
 * - The overlay shows the margin, the border, the padding and the content of the widget.
 * - The panel shows the styles, the final values and the style and the block that supplied each value. The wheel scrolls
 *   the panel.
 * docs/inspector.md describes the panel. */
emp_result_t emp_inspector_start(uint32_t key);

/* Stops the inspector and removes its overlay. It has no effect if the inspector does not run. */
emp_result_t emp_inspector_stop(void);

/* Reads a theme file and sets the theme. Then it reads the file again after each change, until emp_theme_unwatch or
 * emp_stop. A value that the file does not have comes from the theme that was active before.
 * Returns the error of the first read. After an error in a later version of the file, the old theme stays active. The
 * log contains the file, the line and the column of each error.
 * A second call replaces the first one. After an error, nothing changes: no new watch runs, and an old one continues. */
emp_result_t emp_theme_watch(const char *path);

/* Stops the watch. The theme stays active. */
emp_result_t emp_theme_unwatch(void);

#ifdef __cplusplus
}
#endif

#endif
