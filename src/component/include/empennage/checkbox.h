/* The checkbox component. */

#ifndef EMPENNAGE_CHECKBOX_H
#define EMPENNAGE_CHECKBOX_H

#include <empennage/component.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct emp_checkbox_desc {
    const char *text; /* the text beside the checkbox. NULL: none */
    emp_size_t size;
    bool checked;
    bool disabled;

    /* The user changed the value with the mouse, touch or Space. */
    void (*on_change)(lv_obj_t *checkbox, bool checked, void *user_data);

    const emp_style_t *style;             /* for the row with the box and the text */
    const emp_style_t *box_style;         /* for the box, checked or not */
    const emp_style_t *checked_box_style; /* for the box while it is checked. It is stronger than box_style. */
    const char *accessible_name;
    void *user_data;
} emp_checkbox_desc_t;

/* Makes a checkbox. component.h has the rules for all create functions. The box shows the hover, pressed and disabled
 * states of the checkbox. The check mark has the text fields of the box, for example text_color. */
lv_obj_t *emp_checkbox_create(lv_obj_t *parent, const emp_checkbox_desc_t *desc);

/* Changes the value. */
emp_result_t emp_checkbox_set_checked(lv_obj_t *checkbox, bool checked);

/* Returns the value. */
bool emp_checkbox_is_checked(const lv_obj_t *checkbox);

#ifdef __cplusplus
}
#endif

#endif
