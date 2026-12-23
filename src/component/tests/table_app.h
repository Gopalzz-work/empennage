/* An app with a table, for the tests of the table. */

#ifndef TABLE_APP_H
#define TABLE_APP_H

#include <empennage/empennage.h>
#include <lvgl.h>
#include <stdint.h>

/* With EMP_SIZE_MD and a display scale of 1, in pixels. The border of the table has 1 pixel. */
enum {
    TABLE_ROW_HEIGHT = 36,
    TABLE_ROWS_TOP = 1 + TABLE_ROW_HEIGHT /* the first row in the table */
};

typedef struct table_app {
    uint32_t reads;     /* calls of get_cell */
    uint32_t first_row; /* the smallest and the largest row of these calls */
    uint32_t last_row;
    uint32_t selects; /* calls of on_select */
    uint32_t selected;
    emp_window_t *window;
} table_app_t;

/* Two columns: "Row 12" and a text whose length depends on the row. The user data of the table is a table_app_t. */
void table_app_cell(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data);

/* Counts the call. */
void table_app_select(lv_obj_t *table, uint32_t row, void *user_data);

/* Makes a table with the name "Flights" that uses the functions above. on_select can be a different function. */
lv_obj_t *table_app_add(lv_obj_t *parent, table_app_t *app, uint32_t row_count, const emp_style_t *style,
                        void (*on_select)(lv_obj_t *table, uint32_t row, void *user_data));

/* Forgets the calls of get_cell. */
void table_app_forget_reads(table_app_t *app);

/* The widget that scrolls. Its children are the row widgets. */
lv_obj_t *table_app_body(const lv_obj_t *table);

/* Returns true if the row is visible completely. */
bool table_app_shows(const lv_obj_t *table, uint32_t row);

/* Clicks the row with the mouse. The row is visible. */
emp_result_t table_app_click(const lv_obj_t *table, uint32_t row);

#endif
