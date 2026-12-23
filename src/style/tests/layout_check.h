/* Compares the places and the sizes of widgets with expected values at each usual display scale. */

#ifndef LAYOUT_CHECK_H
#define LAYOUT_CHECK_H

#include <empennage/style.h>
#include <lvgl.h>
#include <stddef.h>
#include <stdint.h>

enum { LAYOUT_CHILDREN_MAX = 12 };

/* The place in the parent, from its outer corner, in logical pixels. Use multiples of 4: they are whole display pixels
 * at each scale. */
typedef struct layout_box {
    int32_t x;
    int32_t y;
    int32_t w;
    int32_t h;
} layout_box_t;

/* One container with children. A child without a style is a plain widget. */
typedef struct layout_case {
    const char *name;
    emp_style_t parent;
    size_t child_count;
    const emp_style_t *children;
    layout_box_t expected[LAYOUT_CHILDREN_MAX];
} layout_case_t;

/* Adds a widget without the styles of the LVGL theme. */
lv_obj_t *layout_add(lv_obj_t *parent, const emp_style_t *style);

/* Checks the first count children of the parent at the scales 1, 1.25, 1.5 and 2. The scale is then 1 again. */
void layout_check_children(lv_obj_t *parent, const layout_box_t *expected, size_t count, const char *name);

/* As layout_check_children, for the widget itself. */
void layout_check_widget(lv_obj_t *widget, layout_box_t expected, const char *name);

/* Makes the container, checks it and deletes it. */
void layout_check_case(const layout_case_t *item);

#endif
