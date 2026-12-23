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
} emp_dialog_button_t;

typedef struct emp_dialog_desc {
    const char *title;
    const char *text; /* NULL: none. For other content, use emp_dialog_content. */
    const emp_dialog_button_t *buttons;
    uint32_t button_count;
    emp_dialog_variant_t variant;
    emp_size_t size;
    bool dismissible; /* Escape and a click beside the dialog close it. */

    /* The user selected a button. index is EMP_NO_INDEX for Escape and for a click beside the dialog. Return false to
     * keep the dialog open. NULL: each button closes the dialog. */
    bool (*on_select)(lv_obj_t *dialog, uint32_t index, void *user_data);

    const emp_style_t *style;
    const char *accessible_name;
    void *user_data;
} emp_dialog_desc_t;

/* Opens the dialog immediately. parent is any widget of the window: the dialog covers the full window. When the dialog
 * closes, LVGL deletes it, and the focus returns to the widget that had it before. */
lv_obj_t *emp_dialog_create(lv_obj_t *parent, const emp_dialog_desc_t *desc);

/* Returns the parent for other content, between the text and the buttons. */
lv_obj_t *emp_dialog_content(const lv_obj_t *dialog);

/* Closes the dialog without a call of on_select. The app can call it in a callback of the dialog. */
emp_result_t emp_dialog_close(lv_obj_t *dialog);

#ifdef __cplusplus
}
#endif

#endif
