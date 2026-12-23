/* What the user sees in the panel of the inspector. */

#ifndef EMP_INSPECTOR_VIEW_H
#define EMP_INSPECTOR_VIEW_H

#include <lvgl.h>
#include <stdbool.h>

/* Returns true if the inspector is open in the window of this screen. */
bool view_is_open(const lv_obj_t *screen);

/* Returns true if the text about the selected widget contains this text. */
bool view_has(const lv_obj_t *screen, const char *text);

/* Returns true if the table has this line: the field, its value and its source. part is the title of the part, or NULL
 * for the main part. The function prints a line with a different value or source. */
bool view_has_line(const lv_obj_t *screen, const char *part, const char *field, const char *value, const char *source);

/* Returns true if the table has a line for this field in the main part. */
bool view_has_field(const lv_obj_t *screen, const char *field);

#endif
