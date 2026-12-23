/* Golden images of typical layouts. They contain no text, because a new font changes it. */

#include "layout_check.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>

/* Starts an empty page that fills the window. */
static lv_obj_t *add_page(emp_flow_t flow)
{
    lv_obj_t *screen = emp_test_screen();
    lv_obj_clean(screen);
    lv_obj_remove_style_all(screen);
    const emp_style_t page = {.flow = flow, .w = EMP_FULL, .h = EMP_FULL, .bg = EMP_ZINC_100};
    return layout_add(screen, &page);
}

/* A toolbar, a side bar and an area that fills the window */
static void check_app_frame(void)
{
    static const emp_style_t bar = {.flow = EMP_ROW, .items = EMP_CENTER, .gap = 2, .pad_x = 3, .w = EMP_FULL, .h = 10,
                                    .bg = EMP_WHITE, .border = 1, .border_sides = EMP_SIDE_BOTTOM,
                                    .border_color = EMP_ZINC_300};
    static const emp_style_t logo = {.w = 6, .h = 6, .bg = EMP_BLUE_600, .radius = EMP_RADIUS_MD};
    static const emp_style_t space = {.h = 1, .grow = 1};
    static const emp_style_t button = {.w = 14, .h = 6, .bg = EMP_ZINC_200, .radius = EMP_RADIUS_MD};
    static const emp_style_t body = {.flow = EMP_ROW, .w = EMP_FULL, .grow = 1};
    static const emp_style_t side = {.flow = EMP_COLUMN, .gap = 1, .pad = 2, .w = 20, .h = EMP_FULL,
                                     .bg = EMP_ZINC_800};
    static const emp_style_t entry = {.w = EMP_FULL, .h = 5, .bg = EMP_ZINC_600, .radius = EMP_RADIUS_SM};
    static const emp_style_t area = {.flow = EMP_COLUMN, .justify = EMP_CENTER, .items = EMP_CENTER, .h = EMP_FULL,
                                     .grow = 1};
    static const emp_style_t card = {.w = EMP_FRACTION(3, 4), .h = EMP_FRACTION(1, 2), .max_w = 40, .bg = EMP_WHITE,
                                     .border = 1, .border_color = EMP_ZINC_300, .radius = EMP_RADIUS_LG};
    lv_obj_t *page = add_page(EMP_COLUMN);
    lv_obj_t *top = layout_add(page, &bar);
    (void)layout_add(top, &logo);
    (void)layout_add(top, &space);
    (void)layout_add(top, &button);
    (void)layout_add(top, &button);
    lv_obj_t *middle = layout_add(page, &body);
    lv_obj_t *menu = layout_add(middle, &side);
    for (int i = 0; i < 4; i++) {
        (void)layout_add(menu, &entry);
    }
    (void)layout_add(layout_add(middle, &area), &card);
    emp_check_image("layout_app_frame");
}

/* Cards in a grid. The first one covers two columns, and the third one covers two rows. */
static void check_dashboard(void)
{
    static const emp_style_t grid = {.flow = EMP_GRID, .cols = 3, .rows = 3, .gap = 2, .pad = 3, .w = EMP_FULL,
                                     .h = EMP_FULL};
    static const emp_style_t card = {.justify_self = EMP_STRETCH, .self = EMP_STRETCH, .bg = EMP_WHITE, .border = 1,
                                     .border_color = EMP_ZINC_300, .radius = EMP_RADIUS_LG};
    static const emp_style_t wide = {.col_span = 2, .bg = EMP_BLUE_500};
    static const emp_style_t high = {.row_span = 2, .bg = EMP_EMERALD_500};
    lv_obj_t *parent = layout_add(add_page(EMP_FLOW_NONE), &grid);
    for (int i = 0; i < 6; i++) {
        lv_obj_t *widget = layout_add(parent, &card);
        if (i == 0 || i == 2) {
            emp_check(emp_style_apply(widget, i == 0 ? &wide : &high) == EMP_OK, "the card accepts a span");
        }
    }
    emp_check_image("layout_dashboard");
}

/* Rows with each alignment, a reverse row and a row that wraps */
static void check_rows(void)
{
    static const emp_style_t page = {.gap = 1, .pad = 2};
    static const emp_style_t rows[] = {
        {.flow = EMP_ROW, .justify = EMP_START, .items = EMP_START},
        {.flow = EMP_ROW, .justify = EMP_CENTER, .items = EMP_CENTER},
        {.flow = EMP_ROW, .justify = EMP_END, .items = EMP_END},
        {.flow = EMP_ROW, .justify = EMP_BETWEEN, .items = EMP_CENTER},
        {.flow = EMP_ROW, .justify = EMP_AROUND, .items = EMP_CENTER},
        {.flow = EMP_ROW, .justify = EMP_EVENLY, .items = EMP_CENTER},
        {.flow = EMP_ROW_REVERSE, .items = EMP_CENTER},
    };
    static const emp_style_t row = {.gap = 1, .w = EMP_FULL, .h = 7, .bg = EMP_WHITE};
    static const emp_style_t boxes[] = {{.w = 6, .h = 4, .bg = EMP_BLUE_700}, {.w = 10, .h = 5, .bg = EMP_BLUE_500},
                                        {.w = 14, .h = 3, .bg = EMP_BLUE_300}};
    lv_obj_t *parent = add_page(EMP_COLUMN);
    emp_check(emp_style_apply(parent, &page) == EMP_OK, "the page accepts a gap");
    for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        lv_obj_t *widget = layout_add(parent, &rows[i]);
        emp_check(emp_style_apply(widget, &row) == EMP_OK, "the row accepts a size");
        for (size_t box = 0; box < sizeof(boxes) / sizeof(boxes[0]); box++) {
            (void)layout_add(widget, &boxes[box]);
        }
    }
    emp_check_image("layout_rows");
}

/* Tags of different widths that wrap */
static void check_tags(void)
{
    static const emp_style_t card = {.flow = EMP_ROW_WRAP, .gap = 2, .pad = 4, .w = EMP_FULL, .h = EMP_FIT,
                                     .bg = EMP_WHITE, .radius = EMP_RADIUS_LG};
    static const emp_style_t page = {.pad = 3};
    static const float widths[] = {12, 20, 9, 16, 24, 10, 14, 30, 8, 18, 11};
    lv_obj_t *parent = add_page(EMP_COLUMN);
    emp_check(emp_style_apply(parent, &page) == EMP_OK, "the page accepts a padding");
    lv_obj_t *tags = layout_add(parent, &card);
    for (size_t i = 0; i < sizeof(widths) / sizeof(widths[0]); i++) {
        const emp_style_t tag = {.w = widths[i], .h = 6, .bg = EMP_VIOLET_200, .radius = EMP_RADIUS_FULL};
        (void)layout_add(tags, &tag);
    }
    emp_check_image("layout_tags");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_app_frame();
    check_dashboard();
    check_rows();
    check_tags();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
