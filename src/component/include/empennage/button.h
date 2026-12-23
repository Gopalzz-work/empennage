/* The button component. */

#ifndef EMPENNAGE_BUTTON_H
#define EMPENNAGE_BUTTON_H

#include <empennage/component.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum emp_button_variant {
    EMP_BUTTON_PRIMARY = 0,
    EMP_BUTTON_SECONDARY,
    EMP_BUTTON_OUTLINE,
    EMP_BUTTON_GHOST, /* No background until the mouse is over it. */
    EMP_BUTTON_DANGER
} emp_button_variant_t;

typedef struct emp_button_desc {
    const char *text; /* NULL: no text. The app can add children, for example an image. */
    emp_button_variant_t variant;
    emp_size_t size;
    bool disabled;

    /* The user clicked, touched, or pressed Enter or Space. */
    void (*on_click)(lv_obj_t *button, void *user_data);

    const emp_style_t *style;
    const char *accessible_name;
    void *user_data;
} emp_button_desc_t;

/* Makes a button. component.h has the rules for all create functions. */
lv_obj_t *emp_button_create(lv_obj_t *parent, const emp_button_desc_t *desc);

/* Replaces the text. */
emp_result_t emp_button_set_text(lv_obj_t *button, const char *text);

#ifdef __cplusplus
}
#endif

#endif
