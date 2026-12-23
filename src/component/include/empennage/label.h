/* The label component. */

#ifndef EMPENNAGE_LABEL_H
#define EMPENNAGE_LABEL_H

#include <empennage/component.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum emp_label_variant {
    EMP_LABEL_BODY = 0,
    EMP_LABEL_TITLE,   /* the title of a page */
    EMP_LABEL_HEADING, /* the title of a section */
    EMP_LABEL_CAPTION, /* small text */
    EMP_LABEL_MUTED    /* less important text */
} emp_label_variant_t;

/* A label has no callback and never has the focus. */
typedef struct emp_label_desc {
    const char *text; /* UTF-8. NULL: an empty text */
    emp_label_variant_t variant;

    const emp_style_t *style;
    const char *accessible_name;
    void *user_data;
} emp_label_desc_t;

/* Makes a label. component.h has the rules for all create functions. */
lv_obj_t *emp_label_create(lv_obj_t *parent, const emp_label_desc_t *desc);

/* Replaces the text. */
emp_result_t emp_label_set_text(lv_obj_t *label, const char *text);

#ifdef __cplusplus
}
#endif

#endif
