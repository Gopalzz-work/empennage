#include "layout_check.h"

#include <empennage/testkit.h>
#include <stdbool.h>
#include <stdio.h>

lv_obj_t *layout_add(lv_obj_t *parent, const emp_style_t *style)
{
    lv_obj_t *widget = lv_obj_create(parent);
    lv_obj_remove_style_all(widget);
    lv_obj_set_scrollable(widget, false);
    emp_check(emp_style_apply(widget, style) == EMP_OK, "the widget accepts the style");
    return widget;
}

/* A value that is not a whole number of display pixels gives a failed check. */
static bool is_scaled(int32_t display_pixels, int32_t logical_pixels, float scale)
{
    return (float)display_pixels == (float)logical_pixels * scale;
}

static void check_box(const lv_obj_t *widget, layout_box_t expected, float scale, const char *name, size_t index)
{
    lv_area_t parent;
    lv_area_t area;
    lv_obj_get_coords(lv_obj_get_parent(widget), &parent);
    lv_obj_get_coords(widget, &area);
    const layout_box_t actual = {area.x1 - parent.x1, area.y1 - parent.y1, lv_area_get_width(&area),
                                 lv_area_get_height(&area)};
    char message[256];
    (void)snprintf(message, sizeof(message), "%s, widget %u at scale %.2f: expected %d %d %d %d, got %d %d %d %d", name,
                   (unsigned int)index, (double)scale, (int)expected.x, (int)expected.y, (int)expected.w,
                   (int)expected.h, (int)actual.x, (int)actual.y, (int)actual.w, (int)actual.h);
    emp_check(is_scaled(actual.x, expected.x, scale) && is_scaled(actual.y, expected.y, scale) &&
                  is_scaled(actual.w, expected.w, scale) && is_scaled(actual.h, expected.h, scale),
              message);
}

static const float scales[] = {1.0f, 1.25f, 1.5f, 2.0f};

enum { SCALE_COUNT = sizeof(scales) / sizeof(scales[0]) };

static void use_scale(float scale)
{
    emp_check(emp_test_set_scale(scale) == EMP_OK, "the window changes its scale");
    emp_check(emp_test_run(0) == EMP_OK, "the app draws a frame");
}

void layout_check_children(lv_obj_t *parent, const layout_box_t *expected, size_t count, const char *name)
{
    emp_check(lv_obj_get_child_count(parent) >= count, "the parent has all children");
    for (size_t i = 0; i < SCALE_COUNT; i++) {
        use_scale(scales[i]);
        for (size_t child = 0; child < count; child++) {
            check_box(lv_obj_get_child(parent, (int32_t)child), expected[child], scales[i], name, child);
        }
    }
    use_scale(1.0f);
}

void layout_check_widget(lv_obj_t *widget, layout_box_t expected, const char *name)
{
    for (size_t i = 0; i < SCALE_COUNT; i++) {
        use_scale(scales[i]);
        check_box(widget, expected, scales[i], name, 0);
    }
    use_scale(1.0f);
}

void layout_check_case(const layout_case_t *item)
{
    lv_obj_t *parent = layout_add(emp_test_screen(), &item->parent);
    for (size_t i = 0; i < item->child_count; i++) {
        (void)layout_add(parent, &item->children[i]);
    }
    layout_check_children(parent, item->expected, item->child_count, item->name);
    lv_obj_delete(parent);
}
