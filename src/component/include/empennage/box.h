/* The box: a container for the layout of other widgets. */

#ifndef EMPENNAGE_BOX_H
#define EMPENNAGE_BOX_H

#include <empennage/component.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A box has no callback and no role, and it never has the focus. */
typedef struct emp_box_desc {
    const emp_style_t *style; /* the layout, for example {.flow = EMP_ROW, .gap = 2} */
    const char *accessible_name;
    void *user_data;
} emp_box_desc_t;

/* Makes a box. component.h has the rules for all create functions.
 * - Without a style, a box has the size of its content, no space, no border and no background. Its texts have the color of
 *   its parent.
 * - The focus ring of a child at the edge is complete, because a child can draw up to 4 logical pixels outside of the box.
 *   A larger shadow needs padding in the box.
 * - The mouse goes to the widget behind the box. For a hover or pressed block in the style, call lv_obj_set_clickable.
 * - A box does not scroll. To make it scroll, call lv_obj_set_scrollable(box, true), lv_obj_set_clickable(box, true) and
 *   lv_obj_set_overflow_visible(box, false). The last call cuts the content at the edge, thus add padding for the focus
 *   rings. */
lv_obj_t *emp_box_create(lv_obj_t *parent, const emp_box_desc_t *desc);

#ifdef __cplusplus
}
#endif

#endif
