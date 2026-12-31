/* The inspector for the MCP server. An agent gets the same selection and the same values that the developer sees. */

#ifndef EMP_INTERNAL_INSPECTOR_H
#define EMP_INTERNAL_INSPECTOR_H

#include <lvgl.h>
#include <stdbool.h>

enum {
    EMP_INSPECTOR_HEADER_MAX = 1024, /* bytes in each text, with the terminator. A longer text is cut. */
    EMP_INSPECTOR_NAMES_MAX = 4096,
    EMP_INSPECTOR_COLUMN_MAX = 12288
};

/* The text of the panel. The three columns have the same number of lines. */
typedef struct emp_inspector_text {
    char header[EMP_INSPECTOR_HEADER_MAX]; /* the widget, its box and its styles */
    char names[EMP_INSPECTOR_NAMES_MAX];
    char values[EMP_INSPECTOR_COLUMN_MAX];
    char sources[EMP_INSPECTOR_COLUMN_MAX];
} emp_inspector_text_t;

/* Describes the widget. NULL gives the text for no selection. */
void emp_inspector_describe(lv_obj_t *widget, emp_inspector_text_t *text);

/* Returns the name of the LVGL class, for example "lv_button". */
const char *emp_inspector_class_name(const lv_obj_t *widget);

/* Returns the widget that the developer selected, or NULL if there is none or if the inspector is closed. */
lv_obj_t *emp_inspector_selected(void);

/* Returns true if the inspector is open in the window of this display. It then gets the mouse, and the app gets only the
 * keyboard. */
bool emp_inspector_is_open(const lv_display_t *display);

/* Hides the inspector or shows it again, without a change of the selection. A closed inspector stays closed. */
void emp_inspector_set_hidden(bool hidden);

#endif
