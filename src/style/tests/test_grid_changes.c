/* The cells of a grid follow each change of the children and of the styles, in the same frame and without an allocation
 * in a steady frame. */

#include "layout_check.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stdbool.h>

/* Three columns of 40 and rows of 20 logical pixels */
static const emp_style_t grid_style = {.flow = EMP_GRID, .col_tracks = {10, 10, 10},
                                       .row_tracks = {5, 5, 5, 5, 5}, .w = 30, .h = 50};
static const emp_style_t cell_style = {.w = 10, .h = 5, .bg = EMP_BLUE_500};

static void count_event(lv_event_t *event)
{
    uint32_t *count = lv_event_get_user_data(event);
    (*count)++;
}

static void run_frame(void)
{
    emp_check(emp_test_run(0) == EMP_OK, "the app draws a frame");
}

static lv_obj_t *add_grid(uint32_t child_count)
{
    lv_obj_t *grid = layout_add(emp_test_screen(), &grid_style);
    for (uint32_t i = 0; i < child_count; i++) {
        (void)layout_add(grid, &cell_style);
    }
    return grid;
}

static bool is_in_cell(const lv_obj_t *child, int32_t column, int32_t row)
{
    return lv_obj_get_x(child) == column * 40 && lv_obj_get_y(child) == row * 20;
}

/* Each visible child is in the next cell. */
static bool fills_columns(lv_obj_t *grid, int32_t columns)
{
    bool in_order = true;
    int32_t place = 0;
    const int32_t child_count = (int32_t)lv_obj_get_child_count(grid);
    for (int32_t i = 0; i < child_count; i++) {
        const lv_obj_t *child = lv_obj_get_child(grid, i);
        if (!lv_obj_is_hidden(child)) {
            in_order = in_order && is_in_cell(child, place % columns, place / columns);
            place++;
        }
    }
    return in_order;
}

static bool is_in_order(lv_obj_t *grid)
{
    return fills_columns(grid, 3);
}

/* --- Changes of the children --- */

static void check_children(void)
{
    lv_obj_t *grid = add_grid(5);
    run_frame();
    emp_check(is_in_order(grid), "the children fill the rows");
    lv_obj_t *added = layout_add(grid, &cell_style);
    run_frame();
    emp_check(is_in_cell(added, 2, 1) && is_in_order(grid), "a new child gets the next cell");
    lv_obj_move_to_index(added, 0);
    run_frame();
    emp_check(is_in_cell(added, 0, 0) && is_in_order(grid), "a child with a different index gets a different cell");
    lv_obj_delete(lv_obj_get_child(grid, 1));
    run_frame();
    emp_check(is_in_order(grid), "the other children move after a deletion");
    lv_obj_set_hidden(added, true);
    run_frame();
    emp_check(is_in_order(grid), "a hidden child has no cell");
    lv_obj_set_hidden(added, false);
    run_frame();
    emp_check(is_in_cell(added, 0, 0) && is_in_order(grid), "a visible child has a cell again");

    lv_obj_t *second = add_grid(1);
    lv_obj_set_parent(added, second);
    run_frame();
    emp_check(is_in_cell(added, 1, 0) && is_in_order(grid) && is_in_order(second), "a child can move to another grid");
    lv_obj_delete(second);
    lv_obj_delete(grid);
}

/* --- Changes of the styles --- */

static void check_later_style(void)
{
    static const emp_style_t third_column = {.col_start = 3};
    static const emp_style_t cell = {.col_start = 2, .row_start = 3};
    static const emp_style_t two_columns = {.col_tracks = {10, 10}};
    static const emp_style_t automatic = {.col_start = EMP_ZERO, .row_start = EMP_ZERO};
    lv_obj_t *grid = add_grid(3);
    lv_obj_t *child = lv_obj_get_child(grid, 1);
    run_frame();
    emp_check(is_in_cell(child, 1, 0), "the placement gives the child a cell");
    emp_check(emp_style_apply(child, &third_column) == EMP_OK, "the child accepts a column");
    run_frame();
    emp_check(is_in_cell(child, 2, 0) && is_in_cell(lv_obj_get_child(grid, 2), 0, 1),
              "a later col_start replaces the cell of the placement");
    emp_check(emp_style_apply(child, &cell) == EMP_OK, "the child accepts a cell");
    run_frame();
    emp_check(is_in_cell(child, 1, 2) && is_in_cell(lv_obj_get_child(grid, 2), 1, 0),
              "a later cell replaces the cell of the placement");
    emp_check(emp_style_apply(child, &automatic) == EMP_OK, "the child accepts the zeros");
    run_frame();
    emp_check(is_in_order(grid), "a forced zero gives the child the next cell again");
    emp_check(emp_style_apply(grid, &two_columns) == EMP_OK, "the grid accepts other columns");
    run_frame();
    emp_check(is_in_cell(child, 1, 0) && is_in_cell(lv_obj_get_child(grid, 2), 0, 1), "the grid has two columns now");
    lv_obj_delete(grid);
}

/* A new theme calculates the LVGL styles again, also the tracks. */
static void check_theme(void)
{
    lv_obj_t *grid = add_grid(5);
    run_frame();
    uint32_t changes = 0;
    emp_check(lv_obj_add_event_cb(lv_obj_get_child(grid, 4), count_event, LV_EVENT_STYLE_CHANGED, &changes) != NULL,
              "the test counts the style changes");
    emp_check(emp_theme_set(&emp_theme_dark) == EMP_OK, "the app changes the theme");
    run_frame();
    emp_check(changes > 0U && is_in_order(grid), "the children keep their cells in a new theme");
    emp_check(emp_theme_set(&emp_theme_light) == EMP_OK, "the app changes the theme back");
    lv_obj_delete(grid);
}

static bool has_cell(const lv_obj_t *child)
{
    return lv_obj_get_style_grid_cell_column_pos(child, LV_PART_MAIN) != 0 ||
           lv_obj_get_style_grid_cell_row_pos(child, LV_PART_MAIN) != 0;
}

static void check_other_layout(void)
{
    static const emp_style_t others[] = {{.flow = EMP_ROW}, {.flow = EMP_FLOW_NONE}};
    lv_obj_t *grid = add_grid(5);
    lv_obj_t *app_child = lv_obj_get_child(grid, 4);
    lv_obj_set_grid_cell(app_child, LV_GRID_ALIGN_START, 2, 1, LV_GRID_ALIGN_START, 2, 1);
    for (size_t i = 0; i < sizeof(others) / sizeof(others[0]); i++) {
        run_frame();
        emp_check(is_in_cell(app_child, 2, 2) && is_in_cell(lv_obj_get_child(grid, 3), 0, 1), "the widget is a grid");
        emp_check(emp_style_apply(grid, &others[i]) == EMP_OK, "the widget accepts a different layout");
        run_frame();
        bool any = false;
        for (int32_t child = 0; child < 4; child++) {
            any = any || has_cell(lv_obj_get_child(grid, child));
        }
        emp_check(!any, "the children lose the cells of the placement");
        emp_check(has_cell(app_child), "a child keeps the cell of the app");
        emp_check(emp_style_remove(grid, &others[i]) == EMP_OK, "the widget is a grid again");
    }
    run_frame();
    emp_check(is_in_cell(lv_obj_get_child(grid, 3), 0, 1), "the children get cells again");
    emp_check(emp_style_remove(grid, &grid_style) == EMP_OK, "the widget loses all styles");
    run_frame();
    emp_check(!has_cell(lv_obj_get_child(grid, 3)), "a plain widget leaves no cells");
    lv_obj_delete(grid);
}

/* --- Cells of the app --- */

static void check_app_cells(void)
{
    lv_obj_t *grid = add_grid(3);
    lv_obj_t *child = lv_obj_get_child(grid, 1);
    run_frame();
    /* This is also the cell of the placement, but it must not change now. */
    lv_obj_set_grid_cell(child, LV_GRID_ALIGN_START, 1, 1, LV_GRID_ALIGN_START, 0, 1);
    lv_obj_move_to_index(layout_add(grid, &cell_style), 0);
    run_frame();
    emp_check(is_in_cell(child, 1, 0), "the placement does not change a cell of lv_obj_set_grid_cell");
    emp_check(is_in_cell(lv_obj_get_child(grid, 0), 0, 0) && is_in_cell(lv_obj_get_child(grid, 1), 2, 0) &&
                  is_in_cell(lv_obj_get_child(grid, 3), 0, 1),
              "the other children do not use the cell of the app");
    lv_obj_set_grid_cell(child, LV_GRID_ALIGN_START, 2, 1, LV_GRID_ALIGN_START, 4, 1);
    run_frame();
    emp_check(is_in_cell(child, 2, 4), "the app can change the cell again");
    lv_obj_delete(grid);
}

/* --- Frames --- */

/* Remembers a child that LVGL draws at a wrong place. */
typedef struct drawing {
    int32_t column;
    int32_t row;
    uint32_t count;
    uint32_t wrong_count;
} drawing_t;

static void check_drawing(lv_event_t *event)
{
    drawing_t *drawing = lv_event_get_user_data(event);
    drawing->count++;
    if (!is_in_cell(lv_event_get_current_target_obj(event), drawing->column, drawing->row)) {
        drawing->wrong_count++;
    }
}

static void check_first_frame(void)
{
    lv_obj_t *grid = add_grid(4);
    drawing_t drawing = {.column = 1, .row = 1};
    lv_obj_t *child = layout_add(grid, &cell_style);
    emp_check(lv_obj_add_event_cb(child, check_drawing, LV_EVENT_DRAW_MAIN, &drawing) != NULL, "the test sees the draws");
    run_frame();
    emp_check(drawing.count > 0U && drawing.wrong_count == 0U, "the first frame shows the child in its cell");
    drawing = (drawing_t){.column = 0, .row = 1};
    lv_obj_delete(lv_obj_get_child(grid, 0));
    run_frame();
    emp_check(drawing.count > 0U && drawing.wrong_count == 0U, "no frame shows the child in its old cell");
    lv_obj_delete(grid);
}

/* A written cell is a style change, and only a style change starts another layout. */
static void count_style_changes(lv_obj_t *grid, uint32_t *changes)
{
    bool complete = lv_obj_add_event_cb(grid, count_event, LV_EVENT_STYLE_CHANGED, changes) != NULL;
    const int32_t child_count = (int32_t)lv_obj_get_child_count(grid);
    for (int32_t i = 0; i < child_count; i++) {
        complete = complete && lv_obj_add_event_cb(lv_obj_get_child(grid, i), count_event, LV_EVENT_STYLE_CHANGED,
                                                   changes) != NULL;
    }
    emp_check(complete, "the test counts the style changes");
}

static void check_steady_frames(void)
{
    lv_obj_t *grid = add_grid(8);
    uint32_t changes = 0;
    count_style_changes(grid, &changes);
    run_frame();
    /* The first child is in its cell already, and the grid has its tracks since emp_style_apply. */
    emp_check(changes == 7U * 2U, "the first frame writes the column and the row of each child one time");
    changes = 0;
    uint64_t all = emp_test_allocation_count();
    emp_check(emp_test_run(200) == EMP_OK, "the app runs without a change");
    emp_check(changes == 0U && emp_test_allocation_count() == all, "an idle frame changes and allocates nothing");

    const uint64_t own = emp_test_own_allocation_count();
    uint64_t frame_allocations = 0;
    bool is_equal = true;
    for (uint32_t i = 0; i < 20U; i++) {
        all = emp_test_allocation_count();
        lv_obj_mark_layout_as_dirty(grid);
        (void)lv_obj_invalidate(grid);
        emp_check(emp_test_run(10) == EMP_OK && changes == 0U, "a layout without a new cell writes nothing");
        const uint64_t allocations = emp_test_allocation_count() - all;
        is_equal = is_equal && (i == 0U || allocations == frame_allocations);
        frame_allocations = allocations;
    }
    emp_check(emp_test_own_allocation_count() == own, "Empennage allocates nothing in a steady frame");
    emp_check(is_equal, "each frame needs the same number of allocations of LVGL");
    lv_obj_delete(grid);
}

/* --- Window widths and states --- */

static void check_width_block(void)
{
    static const emp_style_t wide = {.md = {.col_start = 3}};
    static const struct {
        int32_t width;
        bool has_column;
    } windows[] = {{768, true}, {767, false}, {1024, true}, {320, false}};
    lv_obj_t *grid = add_grid(3);
    lv_obj_t *child = lv_obj_get_child(grid, 1);
    emp_check(emp_style_apply(child, &wide) == EMP_OK, "the child accepts a width block");
    run_frame();
    emp_check(is_in_order(grid), "a small window uses the next cell");
    for (size_t i = 0; i < sizeof(windows) / sizeof(windows[0]); i++) {
        emp_check(emp_test_resize(windows[i].width, 240) == EMP_OK, "the window gets a new width");
        run_frame();
        if (windows[i].has_column) {
            emp_check(is_in_cell(child, 2, 0) && is_in_cell(lv_obj_get_child(grid, 2), 0, 1),
                      "from 768 pixels, the child is in the column of the md block");
        } else {
            emp_check(is_in_order(grid), "below 768 pixels, the child is in the next cell again");
        }
    }
    lv_obj_delete(grid);
}

/* Checks that the cells do not change again while the state stays. */
static void check_no_more_changes(const uint32_t *changes, const char *name)
{
    const uint32_t before = *changes;
    const uint64_t own = emp_test_own_allocation_count();
    emp_check(emp_test_run(100) == EMP_OK && *changes == before && emp_test_own_allocation_count() == own, name);
}

/* The second child has the style. Its hover block selects the third column. */
static void check_hover_child(const emp_style_t *style, const char *name)
{
    lv_obj_t *grid = add_grid(3);
    lv_obj_t *child = lv_obj_get_child(grid, 1);
    /* With a size in the style, LVGL always calculates a new layout. */
    emp_check(emp_style_remove(child, &cell_style) == EMP_OK, "the child has no size in its style");
    emp_check(emp_style_apply(child, style) == EMP_OK, "the child accepts a hover block");
    run_frame();
    uint32_t changes = 0;
    count_style_changes(grid, &changes);
    for (int i = 0; i < 2; i++) {
        changes = 0;
        lv_obj_add_state(child, LV_STATE_HOVERED);
        run_frame();
        emp_check(is_in_cell(child, 2, 0) && is_in_cell(lv_obj_get_child(grid, 2), 0, 1), name);
        emp_check(changes > 0U && changes < 10U, "a state change writes a small number of cells");
        check_no_more_changes(&changes, "the hover state does not start more layouts");
        lv_obj_remove_state(child, LV_STATE_HOVERED);
        run_frame();
        emp_check(is_in_order(grid), "the child goes back after the hover state");
        check_no_more_changes(&changes, "the base state does not start more layouts");
    }
    lv_obj_delete(grid);
}

/* The mouse changes the number of columns. */
static void check_hover_columns(void)
{
    static const emp_style_t narrow = {.hover = {.col_tracks = {10, 10}}};
    lv_obj_t *grid = add_grid(5);
    for (int32_t i = 0; i < 5; i++) {
        lv_obj_set_clickable(lv_obj_get_child(grid, i), false); /* The grid then gets the hover state. */
    }
    emp_check(emp_style_apply(grid, &narrow) == EMP_OK, "the grid accepts a hover block");
    run_frame();
    uint32_t changes = 0;
    count_style_changes(grid, &changes);
    for (int i = 0; i < 2; i++) {
        changes = 0;
        emp_check(emp_test_mouse_move(60, 60) == EMP_OK, "the mouse moves to the grid");
        run_frame();
        emp_check(lv_obj_has_state(grid, LV_STATE_HOVERED) && fills_columns(grid, 2),
                  "the hover block of the grid gives two columns");
        emp_check(changes > 0U && changes < 20U, "a state of the grid writes a small number of cells");
        check_no_more_changes(&changes, "the hover state of the grid does not start more layouts");
        emp_check(emp_test_mouse_move(300, 230) == EMP_OK, "the mouse leaves the grid");
        run_frame();
        emp_check(is_in_order(grid), "the grid has three columns again");
        check_no_more_changes(&changes, "the base state of the grid does not start more layouts");
    }
    lv_obj_delete(grid);
}

static const lv_state_t states[] = {LV_STATE_HOVERED, LV_STATE_FOCUS_KEY, LV_STATE_PRESSED, LV_STATE_DISABLED};

enum { STATE_COUNT = sizeof(states) / sizeof(states[0]) };

#define STATE_COLORS .hover = {.bg = EMP_BLUE_600}, .focus = {.bg = EMP_BLUE_700}, .pressed = {.bg = EMP_BLUE_800}, \
                     .disabled = {.bg = EMP_ZINC_400}

/* A state block that does not name the layout must not change it. */
static void check_added_rows(void)
{
    static const emp_style_t automatic = {.flow = EMP_GRID, .cols = 2, .w = 50, .h = EMP_FIT, .gap = 1, STATE_COLORS};
    static const emp_style_t one_row = {.row_tracks = {10}};
    static const emp_style_t child_style = {.w = 10, .h = 5};
    lv_obj_t *grid = layout_add(emp_test_screen(), &automatic);
    for (int i = 0; i < 3; i++) {
        (void)layout_add(grid, &child_style);
    }
    const lv_obj_t *third = lv_obj_get_child(grid, 2);
    run_frame();
    emp_check(lv_obj_get_y(third) == 24 && lv_obj_get_height(grid) == 44, "the grid adds a second row");
    uint32_t changes = 0;
    count_style_changes(grid, &changes);
    for (size_t i = 0; i < STATE_COUNT; i++) {
        lv_obj_add_state(grid, states[i]);
        run_frame();
        emp_check(lv_obj_get_y(third) == 24 && lv_obj_get_height(grid) == 44, "the added row stays in each state");
        check_no_more_changes(&changes, "a state of the grid does not start more layouts");
    }
    emp_check(emp_style_apply(grid, &one_row) == EMP_OK, "the grid accepts one row");
    run_frame();
    emp_check(lv_obj_get_y(third) == 44 && lv_obj_get_height(grid) == 64, "a state also has the rows of a later style");
    for (size_t i = 0; i < STATE_COUNT; i++) {
        lv_obj_remove_state(grid, states[i]);
        run_frame();
        emp_check(lv_obj_get_y(third) == 44 && lv_obj_get_height(grid) == 64, "the rows stay after each state");
    }
    lv_obj_delete(grid);
}

/* The widget is a grid only in a state. */
static void check_grid_in_state(void)
{
    static const emp_style_t style = {.flow = EMP_COLUMN, .hover = {.flow = EMP_GRID, .cols = 2}, .w = 20, .h = 50};
    lv_obj_t *widget = layout_add(emp_test_screen(), &style);
    for (int i = 0; i < 5; i++) {
        (void)layout_add(widget, &cell_style);
    }
    lv_obj_add_state(widget, LV_STATE_HOVERED);
    run_frame();
    emp_check(fills_columns(widget, 2), "the first frame shows the grid of the hover state");
    for (int i = 0; i < 2; i++) {
        lv_obj_remove_state(widget, LV_STATE_HOVERED);
        run_frame();
        emp_check(fills_columns(widget, 1), "the widget is a column in the base state");
        lv_obj_add_state(widget, LV_STATE_HOVERED);
        run_frame();
        emp_check(fills_columns(widget, 2), "the widget is a grid in the hover state");
    }
    lv_obj_delete(widget);
}

/* A child with a state block that does not name a cell */
static void check_child_states(void)
{
    static const emp_style_t colored = {STATE_COLORS};
    lv_obj_t *grid = add_grid(5);
    for (int32_t i = 0; i < 5; i++) {
        emp_check(emp_style_apply(lv_obj_get_child(grid, i), &colored) == EMP_OK, "the child accepts the states");
    }
    for (size_t i = 0; i < STATE_COUNT; i++) {
        for (int32_t child = 0; child < 5; child++) {
            lv_obj_add_state(lv_obj_get_child(grid, child), states[i]);
        }
        run_frame();
        emp_check(is_in_order(grid), "the children keep their cells in each state");
    }
    lv_obj_delete(lv_obj_get_child(grid, 0));
    run_frame();
    emp_check(is_in_order(grid), "children with states get new cells");
    lv_obj_set_grid_cell(lv_obj_get_child(grid, 1), LV_GRID_ALIGN_START, 2, 1, LV_GRID_ALIGN_START, 3, 1);
    run_frame();
    emp_check(is_in_cell(lv_obj_get_child(grid, 1), 2, 3) && is_in_cell(lv_obj_get_child(grid, 2), 1, 0),
              "a child with states keeps the cell of the app");
    lv_obj_delete(grid);
}

/* The app gives the tracks, also if the grid has state blocks. */
static void check_app_tracks(void)
{
    static const int32_t columns[] = {40, 80, LV_GRID_TEMPLATE_LAST};
    static const int32_t rows[] = {60, 20, 20, LV_GRID_TEMPLATE_LAST};
    static const emp_style_t colored = {STATE_COLORS};
    static const emp_style_t two_rows = {.col_tracks = {5, 5, 5}, .hover = {.row_tracks = {5, 5}}};
    lv_obj_t *grid = add_grid(4);
    const lv_obj_t *last = lv_obj_get_child(grid, 3);
    emp_check(emp_style_apply(grid, &colored) == EMP_OK, "the grid accepts the states");
    run_frame();
    lv_obj_set_grid_dsc_array(grid, columns, rows);
    run_frame();
    emp_check(lv_obj_get_x(last) == 40 && lv_obj_get_y(last) == 60, "the grid uses the tracks of the app");
    for (size_t i = 0; i < STATE_COUNT; i++) {
        lv_obj_add_state(grid, states[i]);
        run_frame();
        emp_check(lv_obj_get_x(last) == 40 && lv_obj_get_y(last) == 60, "each state uses the tracks of the app");
    }
    emp_check(emp_style_apply(grid, &two_rows) == EMP_OK, "the grid accepts a later style with tracks");
    run_frame();
    emp_check(lv_obj_get_x(last) == 40 && lv_obj_get_y(last) == 60, "the tracks of the app stay after a later style");
    (void)lv_obj_remove_local_style_prop(grid, LV_STYLE_GRID_COLUMN_DSC_ARRAY, LV_PART_MAIN);
    (void)lv_obj_remove_local_style_prop(grid, LV_STYLE_GRID_ROW_DSC_ARRAY, LV_PART_MAIN);
    run_frame();
    emp_check(lv_obj_get_x(last) == 0 && lv_obj_get_y(last) == 20, "without the tracks of the app, the style applies");
    lv_obj_delete(grid);
}

/* An app can make a plain grid of LVGL after it removed the styles. */
static void check_no_tracks_left(void)
{
    lv_obj_t *grid = add_grid(5);
    run_frame();
    emp_check(emp_style_remove(grid, &grid_style) == EMP_OK, "the app removes the style");
    emp_check(lv_obj_get_style_grid_column_dsc_array(grid, LV_PART_MAIN) == NULL &&
                  lv_obj_get_style_grid_row_dsc_array(grid, LV_PART_MAIN) == NULL,
              "the widget keeps no tracks");
    emp_check(emp_style_apply(grid, &grid_style) == EMP_OK, "the app applies the style again");
    run_frame();
    emp_check(is_in_order(grid), "the widget is a grid again");
    lv_obj_remove_style_all(grid);
    run_frame();
    emp_check(emp_style_apply(grid, &grid_style) == EMP_OK, "the app applies the style after lv_obj_remove_style_all");
    run_frame();
    emp_check(is_in_order(grid), "the widget is a grid after lv_obj_remove_style_all");
    lv_obj_delete(grid);
}

static void check_states(void)
{
    check_added_rows();
    check_grid_in_state();
    check_child_states();
    check_app_tracks();
    check_no_tracks_left();
    static const emp_style_t plain = {.justify_self = EMP_STRETCH, .self = EMP_STRETCH, .hover = {.col_start = 3}};
    static const emp_style_t shadow = {.justify_self = EMP_STRETCH, .self = EMP_STRETCH, .shadow = EMP_SHADOW_MD,
                                       .hover = {.col_start = 3}};
    check_hover_child(&plain, "the hover block moves the child to its column");
    check_hover_child(&shadow, "the hover block moves a child with a shadow to its column");
    check_hover_columns();
}

/* The placement has a limit of 128 rows. The other children stay in the last row. */
static void check_row_limit(void)
{
    static const emp_style_t column = {.flow = EMP_GRID, .w = 10, .h = 50};
    static const emp_style_t small = {.w = 1, .h = 1};
    lv_obj_t *grid = layout_add(emp_test_screen(), &column);
    for (int i = 0; i < 140; i++) {
        (void)layout_add(grid, &small);
    }
    run_frame();
    emp_check(lv_obj_get_y(lv_obj_get_child(grid, 127)) == 127 * 4, "a grid can have 128 rows");
    emp_check(lv_obj_get_y(lv_obj_get_child(grid, 139)) == 127 * 4, "the last row has the other children");
    lv_obj_delete(grid);
}

/* After each start, LVGL gives new numbers to properties. A property of the app must not be one of Empennage. */
static void check_app_properties(void)
{
    lv_obj_t *grid = add_grid(4);
    for (int i = 0; i < 4; i++) {
        const lv_style_prop_t property = lv_style_register_prop(LV_STYLE_PROP_FLAG_LAYOUT_UPDATE);
        emp_check(property != LV_STYLE_PROP_INV, "the app registers a property");
        lv_obj_set_local_style_prop(lv_obj_get_child(grid, 0), property, (lv_style_value_t){.num = 770}, LV_PART_MAIN);
        run_frame();
        emp_check(is_in_order(grid), "a property of the app does not change the cells");
    }
    lv_obj_delete(grid);
}

static void check_all(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_app_properties();
    check_children();
    check_later_style();
    check_theme();
    check_other_layout();
    check_app_cells();
    check_first_frame();
    check_steady_frames();
    check_width_block();
    check_states();
    check_row_limit();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

int main(void)
{
    check_all();
    check_all(); /* The style module registers its LVGL properties again. */
    return emp_check_exit_code();
}
