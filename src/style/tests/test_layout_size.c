/* Sizes: fixed, full, parts of the parent, content, limits, and the border inside the size. */

#include "layout_check.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>

static const emp_style_t fixed[] = {{.w = 10, .h = 5}, {.w = 25, .h = 1, .top = 10}};
static const emp_style_t full[] = {{.w = EMP_FULL, .h = EMP_FULL}};
static const emp_style_t parts[] = {
    {.w = EMP_FRACTION(1, 2), .h = 1},          {.w = EMP_FRACTION(1, 4), .h = 1, .top = 1},
    {.w = EMP_FRACTION(3, 4), .h = 1, .top = 2}, {.w = EMP_FRACTION(2, 5), .h = 1, .top = 3},
    {.w = 1, .h = EMP_FRACTION(1, 2), .top = 4}, {.w = EMP_FRACTION(3, 2), .h = 1, .top = 5},
};
static const emp_style_t limits[] = {
    {.w = 10, .h = 5, .min_w = 20},
    {.w = 50, .h = 5, .max_w = 20, .top = 5},
    {.w = 50, .h = 5, .min_w = 30, .max_w = 20, .top = 10}, /* In CSS, the minimum is stronger. */
    {.w = EMP_FULL, .h = 5, .max_w = EMP_FRACTION(1, 2), .top = 15},
    {.w = 10, .h = 5, .min_w = EMP_FULL, .top = 20},
    {.w = 10, .h = 50, .max_h = 5, .left = 50},
};

static const layout_case_t cases[] = {
    {"fixed size", {.w = 50, .h = 25}, 2, fixed, {{0, 0, 40, 20}, {0, 40, 100, 4}}},
    {"full size", {.w = 50, .h = 25}, 1, full, {{0, 0, 200, 100}}},
    {"full size inside padding and border", {.w = 50, .h = 25, .pad = 2, .border = 4}, 1, full, {{12, 12, 176, 76}}},
    {"parts of the parent", {.w = 100, .h = 26}, 6, parts,
     {{0, 0, 200, 4}, {0, 4, 100, 4}, {0, 8, 300, 4}, {0, 12, 160, 4}, {0, 16, 4, 52}, {0, 20, 600, 4}}},
    {"limits", {.w = 100, .h = 25}, 6, limits,
     {{0, 0, 80, 20}, {0, 20, 80, 20}, {0, 40, 120, 20}, {0, 60, 200, 20}, {0, 80, 400, 20}, {200, 0, 40, 20}}},
};

/* 1/3 is 33 percent in LVGL, and 1/6 is 16 percent. Thus six parts of 1/6 stay in one row. */
static void check_whole_percents(void)
{
    static const emp_style_t parent = {.flow = EMP_ROW_WRAP, .w = 100, .h = 25};
    static const emp_style_t sixth = {.w = EMP_FRACTION(1, 6), .h = 5};
    static const layout_box_t expected[] = {{0, 0, 64, 20},   {64, 0, 64, 20},  {128, 0, 64, 20},
                                            {192, 0, 64, 20}, {256, 0, 64, 20}, {320, 0, 64, 20}};
    static const emp_style_t thirds[] = {{.w = EMP_FRACTION(1, 3), .h = 5}, {.w = EMP_FRACTION(2, 3), .h = 5}};
    static const layout_box_t third_boxes[] = {{0, 0, 132, 20}, {132, 0, 264, 20}};
    lv_obj_t *row = layout_add(emp_test_screen(), &parent);
    for (size_t i = 0; i < 6; i++) {
        (void)layout_add(row, &sixth);
    }
    layout_check_children(row, expected, 6, "six parts of 1/6");
    lv_obj_clean(row);
    (void)layout_add(row, &thirds[0]);
    (void)layout_add(row, &thirds[1]);
    layout_check_children(row, third_boxes, 2, "1/3 and 2/3");
    lv_obj_delete(row);
}

/* The size of the content includes the padding and the border. */
static void check_content(void)
{
    static const emp_style_t row = {.flow = EMP_ROW, .gap = 2, .pad = 3, .border = 4, .w = EMP_FIT, .h = EMP_FIT};
    static const emp_style_t limited = {.flow = EMP_COLUMN, .w = EMP_FIT, .h = EMP_FIT, .min_w = 20, .max_h = 7};
    static const emp_style_t children[] = {{.w = 10, .h = 5}, {.w = 5, .h = 10}};
    lv_obj_t *first = layout_add(emp_test_screen(), &row);
    lv_obj_t *second = layout_add(emp_test_screen(), &limited);
    for (size_t i = 0; i < 2; i++) {
        (void)layout_add(first, &children[i]);
        (void)layout_add(second, &children[i]);
    }
    layout_check_widget(first, (layout_box_t){0, 0, 100, 72}, "content of a row");
    layout_check_widget(second, (layout_box_t){0, 0, 80, 28}, "content of a column with limits");
    lv_obj_delete(first);
    lv_obj_delete(second);
}

/* As box-sizing: border-box in Tailwind. */
static void check_border_box(void)
{
    static const emp_style_t box = {.w = 25, .h = 25, .pad = 2, .border = 4};
    static const emp_style_t left = {.w = 25, .h = 25, .border = 8, .border_sides = EMP_SIDE_LEFT};
    static const emp_style_t fill = {.w = EMP_FULL, .h = EMP_FULL};
    static const layout_box_t in_box = {12, 12, 76, 76};
    static const layout_box_t in_left = {8, 0, 92, 100};
    lv_obj_t *first = layout_add(emp_test_screen(), &box);
    lv_obj_t *second = layout_add(emp_test_screen(), &left);
    (void)layout_add(first, &fill);
    (void)layout_add(second, &fill);
    layout_check_widget(first, (layout_box_t){0, 0, 100, 100}, "the size includes the padding and the border");
    layout_check_children(first, &in_box, 1, "the content is inside the border");
    layout_check_children(second, &in_left, 1, "a side without a border has no space for it");
    lv_obj_delete(first);
    lv_obj_delete(second);
}

static void check_zero(void)
{
    static const emp_style_t box = {.w = 25, .h = 25, .min_w = 30, .left = 5};
    static const emp_style_t zero = {.min_w = EMP_ZERO, .left = EMP_ZERO, .h = EMP_ZERO};
    lv_obj_t *widget = layout_add(emp_test_screen(), &box);
    layout_check_widget(widget, (layout_box_t){20, 0, 120, 100}, "a minimum width");
    emp_check(emp_style_apply(widget, &zero) == EMP_OK, "the widget accepts the zeros");
    layout_check_widget(widget, (layout_box_t){0, 0, 100, 0}, "a forced zero replaces the size and the place");
    lv_obj_delete(widget);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        layout_check_case(&cases[i]);
    }
    check_whole_percents();
    check_content();
    check_border_box();
    check_zero();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
