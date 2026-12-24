/* Flex: the geometry of rows and columns. The expected values come from the rules of CSS. */

#include "layout_check.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>

/* The containers have 200 x 100 logical pixels. */
#define CONTAINER .w = 50, .h = 25

static const emp_style_t two[] = {{.w = 10, .h = 5}, {.w = 10, .h = 10}};
static const emp_style_t centered[] = {{.w = 10, .h = 2}, {.w = 10, .h = 10}};
static const emp_style_t three[] = {{.w = 10, .h = 5}, {.w = 10, .h = 5}, {.w = 10, .h = 5}};
static const emp_style_t wide[] = {{.w = 13, .h = 5}, {.w = 13, .h = 5}};
static const emp_style_t four[] = {{.w = 15, .h = 5}, {.w = 15, .h = 5}, {.w = 15, .h = 5}, {.w = 15, .h = 5}};

static const layout_case_t rows[] = {
    {"row", {.flow = EMP_ROW, .gap = 2, CONTAINER}, 2, two, {{0, 0, 40, 20}, {48, 0, 40, 40}}},
    {"row in the center", {.flow = EMP_ROW, .gap = 2, .justify = EMP_CENTER, .items = EMP_CENTER, .w = 50, .h = 26}, 2,
     centered, {{56, 48, 40, 8}, {104, 32, 40, 40}}},
    {"row at the end", {.flow = EMP_ROW, .gap = 2, .justify = EMP_END, .items = EMP_END, CONTAINER}, 2, two,
     {{112, 80, 40, 20}, {160, 60, 40, 40}}},
    {"space between", {.flow = EMP_ROW, .justify = EMP_BETWEEN, CONTAINER}, 3, three,
     {{0, 0, 40, 20}, {80, 0, 40, 20}, {160, 0, 40, 20}}},
    {"space around", {.flow = EMP_ROW, .justify = EMP_AROUND, CONTAINER}, 2, wide,
     {{24, 0, 52, 20}, {124, 0, 52, 20}}},
    {"space evenly", {.flow = EMP_ROW, .justify = EMP_EVENLY, CONTAINER}, 2, two,
     {{40, 0, 40, 20}, {120, 0, 40, 40}}},
    {"content has no effect without wrap", {.flow = EMP_ROW, .content = EMP_END, CONTAINER}, 2, two,
     {{0, 0, 40, 20}, {40, 0, 40, 40}}},
    {"gap_x replaces gap between columns", {.flow = EMP_ROW, .gap = 2, .gap_x = 5, CONTAINER}, 2, two,
     {{0, 0, 40, 20}, {60, 0, 40, 40}}},
    {"padding and border", {.flow = EMP_ROW, .gap = 1, .pad = 3, .border = 4, CONTAINER}, 2, two,
     {{16, 16, 40, 20}, {60, 16, 40, 40}}},
};

static const layout_case_t columns[] = {
    {"column", {.flow = EMP_COLUMN, .gap = 2, CONTAINER}, 2, two, {{0, 0, 40, 20}, {0, 28, 40, 40}}},
    {"column in the center", {.flow = EMP_COLUMN, .justify = EMP_CENTER, .items = EMP_CENTER, CONTAINER}, 2, two,
     {{80, 20, 40, 20}, {80, 40, 40, 40}}},
    {"column at the end", {.flow = EMP_COLUMN, .gap_y = 1, .justify = EMP_END, .items = EMP_END, CONTAINER}, 2, two,
     {{160, 36, 40, 20}, {160, 60, 40, 40}}},
};

static const layout_case_t reverse[] = {
    {"reverse row", {.flow = EMP_ROW_REVERSE, .gap = 2, CONTAINER}, 2, two, {{160, 0, 40, 20}, {112, 0, 40, 40}}},
    {"reverse row from the start", {.flow = EMP_ROW_REVERSE, .gap = 2, .justify = EMP_START, CONTAINER}, 2, two,
     {{160, 0, 40, 20}, {112, 0, 40, 40}}},
    {"reverse row at the end", {.flow = EMP_ROW_REVERSE, .gap = 2, .justify = EMP_END, CONTAINER}, 2, two,
     {{48, 0, 40, 20}, {0, 0, 40, 40}}},
    {"reverse row, space between", {.flow = EMP_ROW_REVERSE, .justify = EMP_BETWEEN, CONTAINER}, 3, three,
     {{160, 0, 40, 20}, {80, 0, 40, 20}, {0, 0, 40, 20}}},
    {"reverse column", {.flow = EMP_COLUMN_REVERSE, .gap = 2, CONTAINER}, 2, two, {{0, 80, 40, 20}, {0, 32, 40, 40}}},
    {"reverse column at the end", {.flow = EMP_COLUMN_REVERSE, .justify = EMP_END, CONTAINER}, 2, two,
     {{0, 40, 40, 20}, {0, 0, 40, 40}}},
};

static const layout_case_t wraps[] = {
    {"wrap", {.flow = EMP_ROW_WRAP, .gap_x = 2, .gap_y = 1, CONTAINER}, 4, four,
     {{0, 0, 60, 20}, {68, 0, 60, 20}, {136, 0, 60, 20}, {0, 24, 60, 20}}},
    {"wrap, lines at the end", {.flow = EMP_ROW_WRAP, .gap = 2, .content = EMP_END, CONTAINER}, 4, four,
     {{0, 52, 60, 20}, {68, 52, 60, 20}, {136, 52, 60, 20}, {0, 80, 60, 20}}},
    {"wrap, space between lines", {.flow = EMP_ROW_WRAP, .gap_x = 2, .content = EMP_BETWEEN, CONTAINER}, 4, four,
     {{0, 0, 60, 20}, {68, 0, 60, 20}, {136, 0, 60, 20}, {0, 80, 60, 20}}},
    {"column wrap", {.flow = EMP_COLUMN_WRAP, .gap = 2, CONTAINER}, 4, four,
     {{0, 0, 60, 20}, {0, 28, 60, 20}, {0, 56, 60, 20}, {68, 0, 60, 20}}},
    /* CSS makes the lines higher and puts the children in the center of their lines. */
    {"wrap, children in the center", {.flow = EMP_ROW_WRAP, .gap_x = 2, .items = EMP_CENTER, .w = 50, .h = 26}, 4, four,
     {{0, 16, 60, 20}, {68, 16, 60, 20}, {136, 16, 60, 20}, {0, 68, 60, 20}}},
    {"wrap with one line at the end", {.flow = EMP_ROW_WRAP, .items = EMP_END, CONTAINER}, 2, two,
     {{0, 80, 40, 20}, {40, 60, 40, 40}}},
};

static const emp_style_t shares[] = {{.w = 10, .h = 5}, {.h = 5, .grow = 1}, {.h = 5, .grow = 2}};
static const emp_style_t limited[] = {{.h = 5, .grow = 1, .max_w = 10}, {.h = 5, .grow = 1}};
static const emp_style_t minimum[] = {{.h = 5, .grow = 1, .min_w = 40}, {.h = 5, .grow = 1}};
static const emp_style_t high[] = {{.w = 10, .h = 5}, {.w = 10, .grow = 1}};
static const emp_style_t moved[] = {{.w = 10, .h = 5, .translate_x = 2, .translate_y = -1}, {.w = 10, .h = 5}};
static const emp_style_t placed[] = {{.w = 10, .h = 5, .left = 5, .top = 3}, {.w = 10, .h = 5, .left = -1}};

static const layout_case_t children[] = {
    {"grow", {.flow = EMP_ROW, .gap = 2, CONTAINER}, 3, shares, {{0, 0, 40, 20}, {48, 0, 48, 20}, {104, 0, 96, 20}}},
    {"grow with a maximum", {.flow = EMP_ROW, CONTAINER}, 2, limited, {{0, 0, 40, 20}, {40, 0, 160, 20}}},
    {"grow with a minimum", {.flow = EMP_ROW, CONTAINER}, 2, minimum, {{0, 0, 160, 20}, {160, 0, 40, 20}}},
    {"grow in a column", {.flow = EMP_COLUMN, CONTAINER}, 2, high, {{0, 0, 40, 20}, {0, 20, 40, 80}}},
    {"translate", {.flow = EMP_ROW, .pad = 1, CONTAINER}, 2, moved, {{12, 0, 40, 20}, {44, 4, 40, 20}}},
    {"no layout", {.flow = EMP_FLOW_NONE, .pad = 1, CONTAINER}, 2, placed, {{24, 16, 40, 20}, {0, 4, 40, 20}}},
};

/* Differences from CSS that docs/styles.md describes */
static const emp_style_t too_wide[] = {{.w = 30, .h = 5}, {.w = 30, .h = 5}};
static const emp_style_t one[] = {{.w = 10, .h = 5}};
static const emp_style_t grow_margin[] = {{.h = 5, .grow = 1, .margin_x = 2}, {.w = 10, .h = 5}};
static const emp_style_t full_margin[] = {{.w = EMP_FULL, .h = 5, .margin_l = 5}};

static const layout_case_t differences[] = {
    {"the children do not become smaller", {.flow = EMP_ROW, CONTAINER}, 2, too_wide,
     {{0, 0, 120, 20}, {120, 0, 120, 20}}},
    {"space between with too little space", {.flow = EMP_ROW, .justify = EMP_BETWEEN, CONTAINER}, 2, too_wide,
     {{0, 0, 120, 20}, {80, 0, 120, 20}}},
    {"space between with one child in a reverse row", {.flow = EMP_ROW_REVERSE, .justify = EMP_BETWEEN, CONTAINER}, 1,
     one, {{0, 0, 40, 20}}},
    {"the free space includes the margin of a child that grows", {.flow = EMP_ROW, CONTAINER}, 2, grow_margin,
     {{8, 0, 160, 20}, {176, 0, 40, 20}}},
    {"the margin is inside a relative size", {.flow = EMP_ROW, CONTAINER}, 1, full_margin, {{20, 0, 180, 20}}},
};

static void check_cases(const layout_case_t *cases, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        layout_check_case(&cases[i]);
    }
}

/* A later style changes the layout of a widget that has children. */
static void check_change(void)
{
    static const emp_style_t row = {.flow = EMP_ROW, .gap = 2, .justify = EMP_CENTER, CONTAINER};
    static const emp_style_t column = {.flow = EMP_COLUMN, .justify = EMP_START, .gap = EMP_ZERO};
    static const layout_box_t in_row[] = {{56, 0, 40, 20}, {104, 0, 40, 40}};
    static const layout_box_t in_column[] = {{0, 0, 40, 20}, {0, 20, 40, 40}};
    lv_obj_t *parent = layout_add(emp_test_screen(), &row);
    (void)layout_add(parent, &two[0]);
    (void)layout_add(parent, &two[1]);
    layout_check_children(parent, in_row, 2, "the first style");
    emp_check(emp_style_apply(parent, &column) == EMP_OK, "the widget accepts a second style");
    layout_check_children(parent, in_column, 2, "the second style replaces the flow, the gap and the alignment");
    emp_check(emp_style_remove(parent, &column) == EMP_OK, "the app removes the second style");
    layout_check_children(parent, in_row, 2, "the first style applies again");
    lv_obj_set_hidden(lv_obj_get_child(parent, 0), true);
    emp_check(emp_test_run(0) == EMP_OK, "the app draws a frame");
    emp_check(lv_obj_get_x(lv_obj_get_child(parent, 1)) == 80, "a hidden child has no place in the row");
    lv_obj_delete(parent);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_cases(rows, sizeof(rows) / sizeof(rows[0]));
    check_cases(columns, sizeof(columns) / sizeof(columns[0]));
    check_cases(reverse, sizeof(reverse) / sizeof(reverse[0]));
    check_cases(wraps, sizeof(wraps) / sizeof(wraps[0]));
    check_cases(children, sizeof(children) / sizeof(children[0]));
    check_cases(differences, sizeof(differences) / sizeof(differences[0]));
    check_change();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
