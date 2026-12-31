/* The dialog component. It opens above the UI and keeps the keyboard focus until it closes. */

#ifndef EMPENNAGE_DIALOG_H
#define EMPENNAGE_DIALOG_H

#include <empennage/button.h>
#include <empennage/component.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum emp_dialog_variant {
    EMP_DIALOG_DEFAULT = 0,
    EMP_DIALOG_DANGER /* The user confirms an action that destroys data. */
} emp_dialog_variant_t;

typedef struct emp_dialog_button {
    const char *text;
    emp_button_variant_t variant;

    /* Enter selects this button if no other button has the focus. Only one button of a dialog can have it.
     * - The button has the focus when the dialog opens. In a dialog with EMP_DIALOG_DANGER, no widget has the focus then,
     *   thus Space selects nothing.
     * - Enter also selects it while a component without an action for Enter has the focus, for example a checkbox or a text
     *   input. If the text input has on_submit, only on_submit runs.
     * - A select, a tab, and a plain LVGL widget without a role keep Enter for themselves. */
    bool is_default;
} emp_dialog_button_t;

typedef struct emp_dialog_desc {
    const char *title;
    const char *text; /* NULL: none. For other content, use emp_dialog_content. */
    const emp_dialog_button_t *buttons;
    uint32_t button_count; /* up to EMP_DIALOG_BUTTONS_MAX */
    emp_dialog_variant_t variant;
    emp_size_t size;
    bool dismissible; /* Escape and a click beside the dialog close it. */

    /* The user selected a button. index is EMP_NO_INDEX for Escape and for a click beside the dialog. Return false to
     * keep the dialog open. NULL: each button closes the dialog. The callback can delete the dialog, open a different
     * dialog or close the window. The result then has no effect. */
    bool (*on_select)(lv_obj_t *dialog, uint32_t index, void *user_data);

    const emp_style_t *style; /* for the panel in the center */
    const char *accessible_name;
    void *user_data;
} emp_dialog_desc_t;

/* Opens the dialog immediately. parent is any widget of the window: the dialog covers the full window. The returned
 * widget fills the window, and the visible panel is in its center. A panel that is higher than the window scrolls.
 * Then it is the first stop of Tab: Up, Down, Page Up, Page Down, Home and End scroll it.
 * - Until the dialog closes, the UI behind it gets no mouse, touch or keys, and Tab stays in the dialog.
 * - When the dialog closes, LVGL deletes it, and the focus returns to the widget that had it before.
 * - The dialog also closes when LVGL deletes parent. If a dialog opens a second dialog that must stay after it, use a
 *   widget of the window as the parent of the second one.
 * - The title is the name for a screen reader, if there is no accessible_name. */
lv_obj_t *emp_dialog_create(lv_obj_t *parent, const emp_dialog_desc_t *desc);

/* Returns the parent for other content, between the text and the buttons. It is a column, and it uses no space while it is
 * empty. */
lv_obj_t *emp_dialog_content(const lv_obj_t *dialog);

/* Closes the dialog without a call of on_select. The app can call it in a callback of the dialog. */
emp_result_t emp_dialog_close(lv_obj_t *dialog);

#ifdef __cplusplus
}
#endif

#endif
