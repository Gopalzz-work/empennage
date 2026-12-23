/* The descriptor, the rows and the size of a table. */

#include "table_app.h"

#include <empennage/testkit.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static char last_warning[EMP_LOG_MESSAGE_MAX];
static char last_error[EMP_LOG_MESSAGE_MAX];
static uint32_t warning_count;

static void record(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level == EMP_LOG_WARNING) {
        (void)snprintf(last_warning, sizeof(last_warning), "%s", message);
        warning_count++;
    } else if (level == EMP_LOG_ERROR) {
        (void)snprintf(last_error, sizeof(last_error), "%s", message);
    }
}

/* The body has 278 pixels: 7 full rows and a part of the next one. */
static const emp_style_t test_style = {.name = "test table", .h = 80};
enum { WIDGETS = 7 + 2 };

static uint32_t widget_count(const lv_obj_t *table)
{
    return lv_obj_get_child_count(table_app_body(table));
}

/* --- Create --- */

static bool is_error(const emp_table_desc_t *desc, emp_result_t error, const char *word)
{
    last_error[0] = '\0';
    return emp_table_create(emp_test_screen(), desc) == NULL && emp_last_error() == error &&
           strstr(last_error, word) != NULL && lv_obj_get_child_count(emp_test_screen()) == 0U;
}

static void check_errors(void)
{
    static const emp_table_column_t good[] = {{.title = "A"}};
    static const emp_table_column_t bad_align[] = {{.title = "A"}, {.title = "B", .align = EMP_BETWEEN}};
    const float wrong_widths[] = {-1.0f, NAN, INFINITY, EMP_FIT, EMP_FULL};
    emp_table_desc_t desc = {.columns = good, .column_count = 1, .get_cell = table_app_cell, .accessible_name = "T"};
    emp_check(emp_table_create(NULL, &desc) == NULL && emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a table needs a parent");
    emp_check(is_error(NULL, EMP_ERROR_INVALID_ARGUMENT, "columns"), "a table needs a descriptor");
    desc.get_cell = NULL;
    emp_check(is_error(&desc, EMP_ERROR_INVALID_ARGUMENT, "get_cell"), "a table needs get_cell");
    desc.get_cell = table_app_cell;
    desc.size = (emp_size_t)3;
    emp_check(is_error(&desc, EMP_ERROR_INVALID_ARGUMENT, "size"), "a wrong size is an error");
    desc.size = EMP_SIZE_MD;
    desc.column_count = 0;
    emp_check(is_error(&desc, EMP_ERROR_INVALID_ARGUMENT, "columns"), "a table without columns is an error");
    desc.column_count = UINT32_MAX;
    emp_check(is_error(&desc, EMP_ERROR_LIMIT_REACHED, "column_count"), "too many columns are an error");
    desc.columns = bad_align;
    desc.column_count = 2;
    emp_check(is_error(&desc, EMP_ERROR_INVALID_ARGUMENT, "Column 1"), "a wrong align is an error with the column");
    for (size_t i = 0; i < sizeof(wrong_widths) / sizeof(wrong_widths[0]); i++) {
        const emp_table_column_t column = {.title = "A", .width = wrong_widths[i]};
        desc.columns = &column;
        desc.column_count = 1;
        emp_check(is_error(&desc, EMP_ERROR_INVALID_ARGUMENT, "width"), "a wrong width is an error");
    }
    desc.columns = good;
    desc.row_count = UINT32_MAX - 1U;
    emp_check(is_error(&desc, EMP_ERROR_LIMIT_REACHED, "4294967294"), "too many rows are an error");
    desc.row_count = EMP_TABLE_ROWS_MAX + 1U;
    emp_check(is_error(&desc, EMP_ERROR_LIMIT_REACHED, "1000001"), "one row above the limit is an error");
}

static void check_copies(void)
{
    char title[] = "Name";
    emp_table_column_t columns[] = {{.title = title, .width = 20}, {.title = NULL}};
    table_app_t app = {0};
    warning_count = 0;
    lv_obj_t *table = emp_table_create(emp_test_screen(), &(emp_table_desc_t){.columns = columns, .column_count = 2,
                                                                             .row_count = 3, .get_cell = table_app_cell,
                                                                             .user_data = &app});
    emp_check(table != NULL && strstr(last_warning, "accessible_name") != NULL, "a table without a name is a warning");
    columns[0].width = 1000;
    title[0] = 'x';
    emp_check(emp_test_run(0) == EMP_OK && app.reads == 6U && app.last_row == 2U, "the table reads its three rows");
    emp_check(emp_accessibility_role(table) == EMP_ROLE_TABLE, "the role is table");
    emp_check(emp_table_selected(table) == EMP_NO_INDEX, "no row is selected at the start");
    emp_check(lv_obj_get_width(table) == 640 && lv_obj_get_height(table) == 320,
              "a table is as wide as its parent and 80 steps high");
    emp_check(warning_count == 1U, "columns that fit are no warning");
    lv_obj_delete(table);
}

/* --- Rows --- */

static void check_widget_count(void)
{
    static const uint32_t row_counts[] = {8, 1000, 100000, EMP_TABLE_ROWS_MAX};
    for (size_t i = 0; i < sizeof(row_counts) / sizeof(row_counts[0]); i++) {
        table_app_t app = {0};
        lv_obj_t *table = table_app_add(emp_test_screen(), &app, row_counts[i], &test_style, NULL);
        const uint32_t expected = LV_MIN(row_counts[i], (uint32_t)WIDGETS);
        emp_check(widget_count(table) == expected && app.reads == expected * 2U && app.first_row == 0U,
                  "the number of widgets depends on the height of the table");
        table_app_forget_reads(&app);
        emp_check(emp_table_set_selected(table, row_counts[i] - 1U) == EMP_OK && emp_test_run(0) == EMP_OK &&
                      (i == 0U || app.last_row == row_counts[i] - 1U) && table_app_shows(table, row_counts[i] - 1U) &&
                      lv_obj_get_scroll_bottom(table_app_body(table)) == 0,
                  "the last row can be visible, and nothing is below it");
        emp_check(widget_count(table) == expected, "a scroll makes no new widgets");
        lv_obj_delete(table);
    }
}

static void check_few_rows(void)
{
    table_app_t app = {0};
    lv_obj_t *table = table_app_add(emp_test_screen(), &app, 0, &test_style, table_app_select);
    emp_check(app.reads == 0U, "an empty table reads no cells");
    emp_check(emp_test_mouse_move(20, TABLE_ROWS_TOP + 10) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK && emp_test_key(LV_KEY_DOWN, 0) == EMP_OK &&
                  emp_test_key(LV_KEY_END, 0) == EMP_OK && app.selects == 0U,
              "an empty table has no row to select");
    emp_check(emp_table_set_selected(table, 0) == EMP_ERROR_INVALID_ARGUMENT, "the first row does not exist");
    emp_check(emp_table_update(table, 1) == EMP_OK && emp_test_run(0) == EMP_OK && app.reads == 2U &&
                  table_app_click(table, 0) == EMP_OK && app.selects == 1U && app.selected == 0U,
              "the table can get its first row later");
    emp_check(emp_test_mouse_wheel(-1) == EMP_OK && lv_obj_get_scroll_y(table_app_body(table)) == 0,
              "one row does not scroll");
    emp_check(emp_table_update(table, 0) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  emp_table_selected(table) == EMP_NO_INDEX,
              "the table can lose all rows");
    lv_obj_delete(table);
}

static void check_update(void)
{
    table_app_t app = {0};
    lv_obj_t *table = table_app_add(emp_test_screen(), &app, 100000, &test_style, table_app_select);
    emp_check(emp_table_set_selected(table, 50000) == EMP_OK && emp_test_run(0) == EMP_OK, "the app selects a row");
    table_app_forget_reads(&app);
    const int32_t scroll = lv_obj_get_scroll_y(table_app_body(table));
    emp_check(emp_table_update(table, 60000) == EMP_OK && app.reads == WIDGETS * 2U && app.last_row <= 50001U &&
                  lv_obj_get_scroll_y(table_app_body(table)) == scroll && emp_table_selected(table) == 50000U,
              "an update reads the visible cells again and keeps the place and the selection");
    emp_check(emp_table_update(table, UINT32_MAX - 1U) == EMP_ERROR_LIMIT_REACHED && emp_table_selected(table) == 50000U,
              "an update with too many rows changes nothing");
    table_app_forget_reads(&app);
    emp_check(emp_table_update(table, 50000) == EMP_OK && emp_table_selected(table) == EMP_NO_INDEX && app.selects == 0U,
              "an update removes the selection of a row that does not exist, without a callback");
    emp_check(emp_test_run(0) == EMP_OK && table_app_shows(table, 49999) &&
                  lv_obj_get_scroll_bottom(table_app_body(table)) == 0 && app.last_row == 49999U,
              "after an update with fewer rows, the last row is at the bottom");
    emp_check(emp_table_update(table, 3) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  lv_obj_get_scroll_y(table_app_body(table)) == 0 && table_app_click(table, 2) == EMP_OK &&
                  app.selected == 2U,
              "an update can remove most rows");
    emp_check(emp_table_update(table, 100000) == EMP_OK && emp_test_run(0) == EMP_OK && widget_count(table) == WIDGETS &&
                  emp_table_selected(table) == 2U && table_app_click(table, 5) == EMP_OK && app.selected == 5U,
              "an update can add rows");
    lv_obj_delete(table);
}

static void check_selection(void)
{
    table_app_t app = {0};
    lv_obj_t *table = table_app_add(emp_test_screen(), &app, 1000, &test_style, table_app_select);
    emp_check(emp_table_set_selected(table, 500) == EMP_OK && emp_table_selected(table) == 500U &&
                  table_app_shows(table, 500) && !table_app_shows(table, 501),
              "a selected row below the visible rows scrolls to the bottom");
    emp_check(emp_table_set_selected(table, 200) == EMP_OK && table_app_shows(table, 200) && !table_app_shows(table, 199),
              "a selected row above the visible rows scrolls to the top");
    const int32_t scroll = lv_obj_get_scroll_y(table_app_body(table));
    emp_check(emp_table_set_selected(table, 203) == EMP_OK && lv_obj_get_scroll_y(table_app_body(table)) == scroll,
              "a visible row does not scroll");
    emp_check(emp_table_set_selected(table, 1000) == EMP_ERROR_INVALID_ARGUMENT && emp_table_selected(table) == 203U,
              "a row that does not exist is an error");
    emp_check(emp_table_set_selected(table, EMP_NO_INDEX) == EMP_OK && emp_table_selected(table) == EMP_NO_INDEX,
              "the app can remove the selection");
    emp_check(app.selects == 0U, "a selection of the app does not call the app");

    lv_obj_t *plain = lv_obj_create(emp_test_screen());
    emp_check(emp_table_update(plain, 1) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_table_set_selected(NULL, 1) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_table_selected(plain) == EMP_NO_INDEX,
              "a different widget is an error");
    lv_obj_delete(plain);
    lv_obj_delete(table);
}

/* The app selects a row before the first frame. */
static void check_early_calls(void)
{
    static const emp_table_column_t columns[] = {{.title = "A"}};
    table_app_t app = {0};
    lv_obj_t *table = emp_table_create(emp_test_screen(), &(emp_table_desc_t){.columns = columns, .column_count = 1,
                                                                             .row_count = 100, .style = &test_style,
                                                                             .get_cell = table_app_cell,
                                                                             .accessible_name = "T", .user_data = &app});
    emp_check(emp_table_update(table, 1000) == EMP_OK && emp_table_set_selected(table, 900) == EMP_OK &&
                  emp_test_run(0) == EMP_OK && table_app_shows(table, 900),
              "the app can select a row before the first frame");
    lv_obj_delete(table);
}

/* --- Size --- */

static bool at_top(const lv_obj_t *table, uint32_t row)
{
    return table_app_shows(table, row) && !table_app_shows(table, row - 1U);
}

static void check_window_size(void)
{
    static const emp_style_t full = {.h = EMP_FULL};
    table_app_t app = {0};
    lv_obj_t *table = table_app_add(emp_test_screen(), &app, 1000, &full, table_app_select);
    emp_check(emp_table_set_selected(table, 999) == EMP_OK && emp_test_resize(640, 1200) == EMP_OK &&
                  emp_test_run(0) == EMP_OK && table_app_shows(table, 999) &&
                  lv_obj_get_scroll_bottom(table_app_body(table)) == 0 && widget_count(table) == 32U + 2U,
              "a larger window shows more rows, and nothing is below the last row");
    emp_check(emp_test_resize(640, 200) == EMP_OK && emp_test_run(0) == EMP_OK, "the user makes the window smaller");
    table_app_forget_reads(&app);
    emp_check(emp_table_update(table, 1000) == EMP_OK && emp_test_run(0) == EMP_OK && app.reads == (4U + 2U) * 2U,
              "in a smaller window, the table reads fewer rows");
    emp_check(emp_test_resize(640, 60) == EMP_OK && emp_test_key(LV_KEY_NEXT, 0) == EMP_OK &&
                  emp_test_key(LV_KEY_HOME, 0) == EMP_OK && emp_test_key(EMP_KEY_PAGE_DOWN, 0) == EMP_OK &&
                  emp_table_selected(table) == 1U,
              "a table with less space than one row still moves by one row");
    emp_check(emp_test_resize(640, 10) == EMP_OK && emp_test_run(0) == EMP_OK, "a table can be too low for its header");
    emp_check(emp_test_resize(640, 480) == EMP_OK && emp_test_run(0) == EMP_OK && table_app_click(table, 3) == EMP_OK &&
                  app.selected == 3U,
              "the table works again after all sizes");
    lv_obj_delete(table);
}

static void check_scale_and_theme(void)
{
    static const emp_theme_t wide = {.name = "wide", .tokens.spacing = 6};
    table_app_t app = {0};
    lv_obj_t *table = table_app_add(emp_test_screen(), &app, 100000, &test_style, table_app_select);
    emp_check(emp_table_set_selected(table, 50000) == EMP_OK && emp_table_set_selected(table, 40000) == EMP_OK &&
                  emp_test_run(0) == EMP_OK && at_top(table, 40000),
              "a row is at the top");
    static const float scales[] = {1.5f, 3.0f, 0.5f, 1.25f, 1.0f};
    for (size_t i = 0; i < sizeof(scales) / sizeof(scales[0]); i++) {
        emp_check(emp_test_set_scale(scales[i]) == EMP_OK && emp_test_run(0) == EMP_OK && at_top(table, 40000) &&
                      table_app_click(table, 40002) == EMP_OK && app.selected == 40002U,
                  "after a change of the display scale, the same row is at the top");
        emp_check(table_app_click(table, 40001) == EMP_OK, "the user selects a different row");
    }
    emp_check(emp_theme_set(&wide) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  lv_obj_get_height(lv_obj_get_child(table_app_body(table), 0)) == 54 && at_top(table, 40000) &&
                  table_app_click(table, 40002) == EMP_OK && app.selected == 40002U,
              "a theme can change the height of the rows");
    emp_check(emp_theme_set(&emp_theme_light) == EMP_OK && emp_test_run(0) == EMP_OK && at_top(table, 40000),
              "after a change of the theme, the same row is at the top");
    lv_obj_delete(table);
}

/* The rows with the largest scale and the largest font of the app */
static void check_scroll_limit(void)
{
    static const emp_style_t huge = {.name = "huge", .h = EMP_FULL, .text_size = EMP_TEXT_9XL};
    static const emp_table_column_t columns[] = {{.title = "A"}};
    const emp_style_t *const styles[] = {&test_style, &huge};
    emp_check(emp_test_resize(200, 400) == EMP_OK && emp_test_set_scale(8) == EMP_OK, "the display scale is 8");
    for (size_t i = 0; i < 2U; i++) {
        table_app_t app = {0};
        lv_obj_t *table = emp_table_create(
            emp_test_screen(), &(emp_table_desc_t){.columns = columns, .column_count = 1, .size = EMP_SIZE_LG,
                                                   .row_count = EMP_TABLE_ROWS_MAX, .get_cell = table_app_cell,
                                                   .on_select = table_app_select, .style = styles[i],
                                                   .accessible_name = "T", .user_data = &app});
        emp_check(table != NULL && emp_test_run(0) == EMP_OK && emp_test_key(LV_KEY_NEXT, 0) == EMP_OK &&
                      emp_test_key(LV_KEY_END, 0) == EMP_OK && emp_test_run(0) == EMP_OK &&
                      app.last_row == EMP_TABLE_ROWS_MAX - 1U && table_app_shows(table, EMP_TABLE_ROWS_MAX - 1U) &&
                      lv_obj_get_scroll_bottom(table_app_body(table)) == 0,
                  "the last row of the largest table is reachable at the largest scale");
        emp_check(table_app_click(table, EMP_TABLE_ROWS_MAX - 2U) == EMP_OK && app.selected == EMP_TABLE_ROWS_MAX - 2U,
                  "a click selects a row at the end");
        emp_check(emp_test_key(LV_KEY_UP, 0) == EMP_OK && app.selected == EMP_TABLE_ROWS_MAX - 3U,
                  "a key selects a row at the end");
        const int32_t height = lv_obj_get_height(lv_obj_get_child(table_app_body(table), 0));
        emp_check(i == 0U ? height == 352 : height == 500, "the limit is only for the largest font");
        emp_check(emp_table_update(table, 10) == EMP_OK && emp_test_run(0) == EMP_OK &&
                      (i == 0U || lv_obj_get_height(lv_obj_get_child(table_app_body(table), 0)) > 1000),
                  "with fewer rows, the full height is available");
        lv_obj_delete(table);
    }
    emp_check(emp_test_set_scale(1) == EMP_OK && emp_test_resize(640, 480) == EMP_OK, "the display scale is 1 again");
}

static void check_app_font(void)
{
    static const emp_style_t large = {.name = "large", .text_size = EMP_TEXT_4XL};
    table_app_t app = {0};
    lv_obj_t *table = table_app_add(emp_test_screen(), &app, 1000, &test_style, table_app_select);
    const lv_obj_t *row = lv_obj_get_child(table_app_body(table), 0);
    const int32_t old_size = lv_font_get_line_height(lv_obj_get_style_text_font(row, LV_PART_MAIN));
    emp_check(emp_table_set_selected(table, 900) == EMP_OK && emp_style_apply(table, &large) == EMP_OK &&
                  emp_test_run(0) == EMP_OK &&
                  lv_font_get_line_height(lv_obj_get_style_text_font(row, LV_PART_MAIN)) > old_size &&
                  lv_obj_get_height(row) > TABLE_ROW_HEIGHT,
              "the font of the app changes the text and the height of the rows");
    emp_check(lv_obj_get_height(lv_obj_get_child(table, 0)) > TABLE_ROW_HEIGHT, "the header also becomes higher");
    emp_check(table_app_click(table, (uint32_t)(lv_obj_get_scroll_y(table_app_body(table)) / lv_obj_get_height(row)) + 1U) ==
                      EMP_OK &&
                  app.selects == 1U && app.selected == emp_table_selected(table),
              "the user can select one of the higher rows");
    lv_obj_delete(table);
}

/* --- Columns --- */

static void check_columns(void)
{
    static const emp_table_column_t columns[] = {{.title = "A", .width = 20}, {.title = "B"}, {.title = "C"}};
    static const emp_table_column_t wide[] = {{.title = "A", .width = 100}, {.title = "B", .width = 100}, {.title = "C"}};
    table_app_t app = {0};
    emp_table_desc_t desc = {.columns = columns, .column_count = 3, .row_count = 3, .get_cell = table_app_cell,
                             .accessible_name = "T", .user_data = &app};
    warning_count = 0;
    lv_obj_t *table = emp_table_create(emp_test_screen(), &desc);
    emp_check(table != NULL && emp_test_run(0) == EMP_OK, "the app shows three columns");
    const lv_obj_t *header = lv_obj_get_child(table, 0);
    emp_check(lv_obj_get_width(lv_obj_get_child(header, 0)) == 80 && lv_obj_get_width(lv_obj_get_child(header, 1)) == 279 &&
                  lv_obj_get_width(lv_obj_get_child(header, 2)) == 279 && warning_count == 0U,
              "columns without a width share the free width");
    lv_obj_delete(table);
    desc.columns = wide;
    table = emp_table_create(emp_test_screen(), &desc);
    emp_check(table != NULL && emp_test_run(0) == EMP_OK && emp_table_update(table, 2) == EMP_OK &&
                  emp_test_run(0) == EMP_OK && emp_test_resize(600, 480) == EMP_OK && emp_test_run(0) == EMP_OK,
              "the app shows columns that are too wide");
    emp_check(warning_count == 1U && strstr(last_warning, "wider") != NULL,
              "columns that are wider than the table are one warning");
    emp_check(emp_test_resize(640, 480) == EMP_OK, "the window has its old size");
    lv_obj_delete(table);
}

/* --- Children --- */

static void check_deleted_children(void)
{
    for (int part = 0; part < 3; part++) {
        table_app_t app = {0};
        lv_obj_t *table = table_app_add(emp_test_screen(), &app, 1000, &test_style, table_app_select);
        emp_check(emp_table_set_selected(table, 100) == EMP_OK, "the app selects a row");
        if (part == 2) {
            lv_obj_clean(table);
        } else {
            lv_obj_delete(lv_obj_get_child(table, part));
        }
        emp_check(emp_test_run(20) == EMP_OK && emp_table_update(table, 900) == EMP_OK &&
                      emp_table_set_selected(table, 800) == EMP_OK && emp_test_key(LV_KEY_NEXT, 0) == EMP_OK &&
                      emp_test_key(LV_KEY_DOWN, 0) == EMP_OK && emp_test_run(20) == EMP_OK &&
                      emp_table_selected(table) == 801U,
                  "a table without its children causes no error");
        lv_obj_set_state(table, LV_STATE_DISABLED, true);
        lv_obj_delete(table);
    }
    table_app_t app = {0};
    lv_obj_t *table = table_app_add(emp_test_screen(), &app, 1000, &test_style, table_app_select);
    lv_obj_clean(table_app_body(table));
    lv_obj_clean(lv_obj_get_child(table, 0));
    emp_check(emp_table_update(table, 900) == EMP_OK && emp_table_set_selected(table, 800) == EMP_OK &&
                  emp_test_run(20) == EMP_OK,
              "a table without rows and columns causes no error");
    lv_obj_delete(table);
}

int main(void)
{
    emp_check(emp_table_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_NOT_STARTED,
              "a table needs a running app");
    emp_log_set(record, NULL);
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 640, .height = 480}) == EMP_OK, "the test app starts");
    check_errors();
    check_copies();
    check_widget_count();
    check_few_rows();
    check_update();
    check_selection();
    check_early_calls();
    check_window_size();
    check_scale_and_theme();
    check_scroll_limit();
    check_app_font();
    check_columns();
    check_deleted_children();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_check(emp_table_update(NULL, 1) == EMP_ERROR_NOT_STARTED, "a set function needs a running app");
    return emp_check_exit_code();
}
