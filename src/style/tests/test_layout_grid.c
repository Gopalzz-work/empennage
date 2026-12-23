/* Grid: tracks, spans, alignment and the place of the children. The expected cells come from the rules of CSS for
 * grid-auto-flow: row. */

#include "layout_check.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>

/* --- Tracks --- */

#define FILL .justify_self = EMP_STRETCH, .self = EMP_STRETCH

static const emp_style_t bars[] = {{.h = 5, .justify_self = EMP_STRETCH}, {.h = 5, .justify_self = EMP_STRETCH},
                                   {.h = 5, .justify_self = EMP_STRETCH}, {.h = 5, .justify_self = EMP_STRETCH},
                                   {.h = 5, .justify_self = EMP_STRETCH}};
static const emp_style_t fill[] = {{FILL}, {FILL}, {FILL}, {FILL}, {FILL}};
static const emp_style_t mixed[] = {{FILL}, {FILL}, {.w = 5, .h = 5}, {FILL}};
static const emp_style_t blocks[] = {{.w = 5, .h = 5}, {.w = 10, .h = 3}, {.w = 3, .h = 10}};

static const layout_case_t tracks[] = {
    {"equal columns", {.flow = EMP_GRID, .cols = 3, .gap = 2, .w = 52, .h = 25}, 5, bars,
     {{0, 0, 64, 20}, {72, 0, 64, 20}, {144, 0, 64, 20}, {0, 28, 64, 20}, {72, 28, 64, 20}}},
    {"equal columns and rows", {.flow = EMP_GRID, .cols = 2, .rows = 2, .gap_x = 2, .gap_y = 1, .w = 52, .h = 25}, 4,
     fill, {{0, 0, 100, 48}, {108, 0, 100, 48}, {0, 52, 100, 48}, {108, 52, 100, 48}}},
    {"fixed, shared and content tracks",
     {.flow = EMP_GRID, .col_tracks = {10, EMP_FR(1), EMP_FIT}, .row_tracks = {5, EMP_FR(1)}, .w = 50, .h = 25}, 4,
     mixed, {{0, 0, 40, 20}, {40, 0, 140, 20}, {180, 0, 20, 20}, {0, 20, 40, 80}}},
    {"unequal shares", {.flow = EMP_GRID, .col_tracks = {EMP_FR(1), EMP_FR(3)}, .rows = 1, .w = 40, .h = 25}, 2, fill,
     {{0, 0, 40, 100}, {40, 0, 120, 100}}},
    {"no tracks: one column", {.flow = EMP_GRID, .gap = 1, .w = 50, .h = 25}, 2, bars,
     {{0, 0, 200, 20}, {0, 24, 200, 20}}},
    {"more rows than tracks", {.flow = EMP_GRID, .cols = 2, .row_tracks = {10}, .gap = 2, .w = 52, .h = 50}, 5, bars,
     {{0, 0, 100, 20}, {108, 0, 100, 20}, {0, 48, 100, 20}, {108, 48, 100, 20}, {0, 76, 100, 20}}},
    {"padding and border", {.flow = EMP_GRID, .cols = 2, .rows = 1, .pad = 2, .border = 4, .w = 56, .h = 25}, 2, fill,
     {{12, 12, 100, 76}, {112, 12, 100, 76}}},
};

/* --- Alignment --- */

static const emp_style_t selves[] = {
    {.w = 10, .h = 5},
    {.w = 10, .h = 5, .justify_self = EMP_CENTER, .self = EMP_CENTER},
    {.w = 10, .h = 5, .justify_self = EMP_END, .self = EMP_END},
    {.w = 10, .h = 5, .justify_self = EMP_STRETCH, .self = EMP_START},
};
static const emp_style_t squares[] = {{FILL}, {FILL}, {FILL}, {FILL}};

static const layout_case_t aligns[] = {
    {"place in the cell", {.flow = EMP_GRID, .col_tracks = {20, 20}, .row_tracks = {13, 13}, .w = 50, .h = 26}, 4,
     selves, {{0, 0, 40, 20}, {100, 16, 40, 20}, {40, 84, 40, 20}, {80, 52, 80, 20}}},
    {"tracks at the end",
     {.flow = EMP_GRID, .col_tracks = {10, 10}, .row_tracks = {5, 5}, .justify = EMP_END, .content = EMP_CENTER,
      .w = 50, .h = 22}, 4, squares, {{120, 24, 40, 20}, {160, 24, 40, 20}, {120, 44, 40, 20}, {160, 44, 40, 20}}},
    {"space between tracks",
     {.flow = EMP_GRID, .col_tracks = {10, 10}, .row_tracks = {5, 5}, .justify = EMP_BETWEEN, .content = EMP_BETWEEN,
      .w = 50, .h = 25}, 4, squares, {{0, 0, 40, 20}, {160, 0, 40, 20}, {0, 80, 40, 20}, {160, 80, 40, 20}}},
    {"space evenly and around",
     {.flow = EMP_GRID, .col_tracks = {10, 10}, .row_tracks = {5, 5}, .justify = EMP_EVENLY, .content = EMP_AROUND,
      .w = 50, .h = 26}, 4, squares, {{40, 16, 40, 20}, {120, 16, 40, 20}, {40, 68, 40, 20}, {120, 68, 40, 20}}},
};

/* --- Cells. Each column has 40 and each row has 20 logical pixels. --- */

#define CELLS .flow = EMP_GRID, .w = 40, .h = 25, .row_tracks = {5, 5, 5, 5, 5}
#define COLUMN(number) ((number) * 40)
#define ROW(number) ((number) * 20)

static const emp_style_t spans[] = {{.col_span = 3, FILL}, {.col_span = 2, FILL}, {FILL}, {FILL}, {FILL}};
static const emp_style_t row_spans[] = {{.row_span = 2, FILL}, {FILL}, {FILL}, {FILL}, {FILL}};
static const emp_style_t both[] = {{FILL}, {.col_start = 1, .row_start = 1, FILL}, {FILL},
                                   {.col_start = 3, .row_start = 1, FILL}, {FILL}};
static const emp_style_t only_rows[] = {{FILL}, {.row_start = 1, FILL}, {.row_start = 2, FILL}, {.row_start = 1, FILL},
                                        {FILL}};
static const emp_style_t only_columns[] = {{.col_start = 2, FILL}, {FILL}, {.col_start = 1, FILL}, {FILL},
                                           {.col_start = 2, FILL}};
static const emp_style_t row_and_cell[] = {{.row_start = 1, .col_span = 2, FILL}, {.col_start = 2, .row_start = 1, FILL},
                                           {FILL}};
static const emp_style_t outside[] = {{.col_start = 5, FILL}, {.col_span = 12, FILL}, {.col_start = 3, .col_span = 2, FILL}};

static const layout_case_t cells[] = {
    /* A later child does not fill the free cell at the end of the first row. */
    {"column spans", {CELLS, .cols = 4}, 5, spans,
     {{COLUMN(0), ROW(0), 120, 20}, {COLUMN(0), ROW(1), 80, 20}, {COLUMN(2), ROW(1), 40, 20},
      {COLUMN(3), ROW(1), 40, 20}, {COLUMN(0), ROW(2), 40, 20}}},
    {"row spans", {CELLS, .col_tracks = {10, 10, 10}}, 5, row_spans,
     {{COLUMN(0), ROW(0), 40, 40}, {COLUMN(1), ROW(0), 40, 20}, {COLUMN(2), ROW(0), 40, 20},
      {COLUMN(1), ROW(1), 40, 20}, {COLUMN(2), ROW(1), 40, 20}}},
    {"children with a cell come first", {CELLS, .col_tracks = {10, 10, 10}}, 5, both,
     {{COLUMN(1), ROW(0), 40, 20}, {COLUMN(0), ROW(0), 40, 20}, {COLUMN(0), ROW(1), 40, 20},
      {COLUMN(2), ROW(0), 40, 20}, {COLUMN(1), ROW(1), 40, 20}}},
    {"children with only a row come second", {CELLS, .col_tracks = {10, 10, 10}}, 5, only_rows,
     {{COLUMN(2), ROW(0), 40, 20}, {COLUMN(0), ROW(0), 40, 20}, {COLUMN(0), ROW(1), 40, 20},
      {COLUMN(1), ROW(0), 40, 20}, {COLUMN(1), ROW(1), 40, 20}}},
    {"children with only a column", {CELLS, .col_tracks = {10, 10, 10}}, 5, only_columns,
     {{COLUMN(1), ROW(0), 40, 20}, {COLUMN(2), ROW(0), 40, 20}, {COLUMN(0), ROW(1), 40, 20},
      {COLUMN(1), ROW(1), 40, 20}, {COLUMN(1), ROW(2), 40, 20}}},
    {"a span does not cover a cell in use", {CELLS, .cols = 4}, 3, row_and_cell,
     {{COLUMN(2), ROW(0), 80, 20}, {COLUMN(1), ROW(0), 40, 20}, {COLUMN(0), ROW(0), 40, 20}}},
    /* A difference from CSS: LVGL adds no columns. */
    {"columns outside the grid", {CELLS, .col_tracks = {10, 10, 10}}, 3, outside,
     {{COLUMN(2), ROW(0), 40, 20}, {COLUMN(0), ROW(1), 120, 20}, {COLUMN(2), ROW(2), 40, 20}}},
};

/* Differences from CSS that docs/styles.md describes */
static const emp_style_t wide_span[] = {{.w = 30, .h = 5, .col_span = 2}, {.w = 5, .h = 5}, {.w = 5, .h = 5}};
static const emp_style_t full[] = {{.w = EMP_FULL, .h = 5}};

static const layout_case_t differences[] = {
    {"a child with a span does not change a content track",
     {.flow = EMP_GRID, .col_tracks = {EMP_FIT, 10}, .w = 50, .h = 25}, 3, wide_span,
     {{0, 0, 120, 20}, {0, 20, 20, 20}, {20, 20, 20, 20}}},
    {"the full size is the size of the grid", {.flow = EMP_GRID, .cols = 2, .w = 50, .h = 25}, 1, full,
     {{0, 0, 200, 20}}},
    {"a child does not fill its cell", {.flow = EMP_GRID, .cols = 2, .rows = 1, .w = 50, .h = 25}, 1, blocks,
     {{0, 0, 20, 20}}},
};

/* --- Size of the content --- */

static void check_content(void)
{
    static const emp_style_t grid = {.flow = EMP_GRID, .col_tracks = {EMP_FIT, EMP_FIT}, .gap = 1, .pad = 2,
                                     .w = EMP_FIT, .h = EMP_FIT};
    static const emp_style_t equal = {.flow = EMP_GRID, .cols = 2, .rows = 2, .w = EMP_FIT, .h = EMP_FIT};
    static const layout_box_t expected[] = {{8, 8, 20, 20}, {32, 8, 40, 12}, {8, 32, 12, 40}};
    static const layout_box_t shared[] = {{0, 0, 20, 20}, {20, 0, 40, 12}, {0, 20, 12, 40}};
    lv_obj_t *first = layout_add(emp_test_screen(), &grid);
    lv_obj_t *second = layout_add(emp_test_screen(), &equal);
    for (size_t i = 0; i < 3; i++) {
        (void)layout_add(first, &blocks[i]);
        (void)layout_add(second, &blocks[i]);
    }
    layout_check_children(first, expected, 3, "content tracks");
    layout_check_widget(first, (layout_box_t){0, 0, 80, 80}, "a grid with the size of its content");
    /* A difference from CSS: the tracks are not equal. */
    layout_check_children(second, shared, 3, "equal tracks in a grid with the size of its content");
    layout_check_widget(second, (layout_box_t){0, 0, 60, 60}, "equal tracks and the size of the content");
    lv_obj_delete(first);
    lv_obj_delete(second);
}

static void check_cases(const layout_case_t *cases, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        layout_check_case(&cases[i]);
    }
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_cases(tracks, sizeof(tracks) / sizeof(tracks[0]));
    check_cases(aligns, sizeof(aligns) / sizeof(aligns[0]));
    check_cases(cells, sizeof(cells) / sizeof(cells[0]));
    check_cases(differences, sizeof(differences) / sizeof(differences[0]));
    check_content();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
