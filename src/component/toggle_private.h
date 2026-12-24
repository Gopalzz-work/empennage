/* A toggle is a component with the values on and off: the checkbox and the switch. It is a row with an indicator and a
 * text. A click on the full row, or Space, changes the value. */

#ifndef EMP_TOGGLE_PRIVATE_H
#define EMP_TOGGLE_PRIVATE_H

#include "component_private.h"

/* The appearance of the indicator for one value: a box with a mark. The mark is a text or a filled shape. */
typedef struct emp_indicator {
    const emp_style_t *box;
    const emp_style_t *mark; /* NULL: no mark */
    const char *mark_text; /* NULL: the mark is a shape. */
} emp_indicator_t;

/* The appearance of a component. The tables have EMP_SIZE_COUNT styles. */
typedef struct emp_toggle_look {
    emp_indicator_t off;
    emp_indicator_t on;
    const emp_style_t *box_sizes;
    const emp_style_t *mark_sizes; /* NULL: the mark has no size of its own. */
} emp_toggle_look_t;

/* The data of a toggle. The component type has data_size = sizeof(emp_toggle_t) and release = emp_toggle_release. */
typedef struct emp_toggle {
    emp_component_t component;
    /* A toggle has one indicator for each value, and one of them is hidden. Thus a change of the value needs no memory
     * and cannot fail. They are NULL after the app deletes the children. */
    lv_obj_t *off_indicator;
    lv_obj_t *on_indicator;
    bool is_on;
    void (*on_change)(lv_obj_t *toggle, bool on, void *user_data);
} emp_toggle_t;

/* The fields of the public descriptors */
typedef struct emp_toggle_desc {
    const char *text;
    emp_size_t size;
    bool on;
    void (*on_change)(lv_obj_t *toggle, bool on, void *user_data);
    const emp_style_t *style;
    const emp_style_t *box_style;    /* for both boxes. NULL: none */
    const emp_style_t *on_box_style; /* for the box of the value on, after box_style. NULL: none */
    const emp_style_t *mark_style;   /* for both marks. NULL: none */
    emp_component_desc_t common;
} emp_toggle_desc_t;

/* The full create function of a component */
lv_obj_t *emp_toggle_create(const emp_component_type_t *type, const emp_toggle_look_t *look, lv_obj_t *parent,
                            const emp_toggle_desc_t *desc);

/* The set and get functions of a component */
emp_result_t emp_toggle_set(lv_obj_t *widget, const emp_component_type_t *type, bool on);
bool emp_toggle_is_on(const lv_obj_t *widget, const emp_component_type_t *type);

/* LVGL deletes the widget before its indicators. They must not write into the data after this call. */
void emp_toggle_release(void *data);

#endif
