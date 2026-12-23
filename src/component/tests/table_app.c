#include "table_app.h"

#include <empennage/testkit.h>

#include <stdio.h>

void table_app_cell(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data)
{
    static const char *const notes[] = {"", "On time", "Late", "The gate changed, and the passengers wait there"};
    (void)table;
    table_app_t *app = user_data;
    app->first_row = app->reads == 0U || row < app->first_row ? row : app->first_row;
    app->last_row = app->reads == 0U || row > app->last_row ? row : app->last_row;
    app->reads++;
    const int length = column == 0U ? snprintf(text, size, "Row %u", (unsigned int)row)
                                    : snprintf(text, size, "%s", notes[row % 4U]);
    emp_check(length >= 0 && (size_t)length < size, "the cell has space for the text");
}

void table_app_select(lv_obj_t *table, uint32_t row, void *user_data)
{
    (void)table;
    table_app_t *app = user_data;
    app->selects++;
    app->selected = row;
}

lv_obj_t *table_app_add(lv_obj_t *parent, table_app_t *app, uint32_t row_count, const emp_style_t *style,
                        void (*on_select)(lv_obj_t *table, uint32_t row, void *user_data))
{
    static const emp_table_column_t columns[] = {{.title = "Flight", .width = 30}, {.title = "Note"}};
    lv_obj_t *table = emp_table_create(parent, &(emp_table_desc_t){
                                                   .columns = columns,
                                                   .column_count = 2,
                                                   .row_count = row_count,
                                                   .get_cell = table_app_cell,
                                                   .on_select = on_select,
                                                   .style = style,
                                                   .accessible_name = "Flights",
                                                   .user_data = app,
                                               });
    emp_check(table != NULL && emp_test_run(0) == EMP_OK, "the app shows a table");
    return table;
}

void table_app_forget_reads(table_app_t *app)
{
    app->reads = 0;
    app->first_row = 0;
    app->last_row = 0;
}

lv_obj_t *table_app_body(const lv_obj_t *table)
{
    return lv_obj_get_child(table, 1);
}

/* The top of the row in the body, in display pixels */
static int32_t row_top(const lv_obj_t *table, uint32_t row)
{
    const lv_obj_t *body = table_app_body(table);
    return (int32_t)row * lv_obj_get_height(lv_obj_get_child(body, 0)) - lv_obj_get_scroll_y(body);
}

bool table_app_shows(const lv_obj_t *table, uint32_t row)
{
    const lv_obj_t *body = table_app_body(table);
    const int32_t top = row_top(table, row);
    return top >= 0 && top + lv_obj_get_height(lv_obj_get_child(body, 0)) <= lv_obj_get_height(body);
}

emp_result_t table_app_click(const lv_obj_t *table, uint32_t row)
{
    lv_area_t body;
    lv_obj_get_coords(table_app_body(table), &body);
    const float scale = emp_display_scale(lv_obj_get_display(table));
    const int32_t y = body.y1 + row_top(table, row) + lv_obj_get_height(lv_obj_get_child(table_app_body(table), 0)) / 2;
    emp_result_t result = emp_test_mouse_move((float)(body.x1 + 20) / scale, (float)y / scale);
    result = result == EMP_OK ? emp_test_mouse_button(true) : result;
    result = result == EMP_OK ? emp_test_mouse_button(false) : result;
    return result == EMP_OK ? emp_test_run(20) : result;
}
