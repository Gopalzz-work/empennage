/* The parts of the inspector that its sources share. */

#ifndef EMP_INSPECTOR_PRIVATE_H
#define EMP_INSPECTOR_PRIVATE_H

#include <emp_internal/inspector.h>
#include <lvgl.h>
#include <stdbool.h>

/* --- emp_inspector_box.c: the areas of a widget --- */

/* Each area contains the next one. */
typedef enum emp_box_area {
    EMP_BOX_MARGIN,
    EMP_BOX_BORDER,
    EMP_BOX_PADDING,
    EMP_BOX_CONTENT,
    EMP_BOX_AREA_COUNT
} emp_box_area_t;

typedef struct emp_box {
    lv_area_t areas[EMP_BOX_AREA_COUNT]; /* the outer edges, in display pixels */
} emp_box_t;

/* Reads the areas. The layout of the widget must be up to date. */
emp_box_t emp_box_of(const lv_obj_t *widget);

bool emp_box_is_equal(const emp_box_t *first, const emp_box_t *second);

/* Returns the smallest area that contains the full drawing. */
lv_area_t emp_box_drawn_area(const emp_box_t *box);

/* Draws each area with its own color. */
void emp_box_draw(lv_layer_t *layer, const emp_box_t *box);

#endif
