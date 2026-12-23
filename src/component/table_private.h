/* The parts of the table. A row is one widget that draws the texts of its cells itself, thus the number of widgets does not
 * depend on the number of columns, and new texts need no memory of LVGL. */

#ifndef EMP_TABLE_PRIVATE_H
#define EMP_TABLE_PRIVATE_H

#include "component_private.h"

#include <empennage/table.h>

enum { EMP_TABLE_TEXT_SIZE = 256 }; /* bytes of one cell or title, with the terminator */

/* The data of a table. A slot is a place for a row: the row widget with the same index in the body, the number of the row
 * that it shows, and the texts of its cells. */
typedef struct emp_table {
    emp_component_t component;
    lv_obj_t *widget;
    lv_obj_t *header; /* It has one child for each column. The position of the child is the position of the column. */
    lv_obj_t *body;   /* It scrolls. Its children are the row widgets. Both are NULL after the app deletes them. */

    uint32_t column_count;
    emp_align_t *aligns; /* one for each column */
    char *titles;        /* EMP_TABLE_TEXT_SIZE bytes for each column */
    bool warned;         /* The log has the warning about columns that are too wide. */

    uint32_t row_count;
    uint32_t selected; /* EMP_NO_INDEX: none */
    uint32_t pressed;  /* the row of the last press. A widget can get a different row before the release. */
    int32_t row_height; /* display pixels. 0 before the first layout */
    emp_size_t size;

    uint32_t slot_count;
    uint32_t *slot_rows; /* EMP_NO_INDEX: the widget is hidden. */
    char *texts;         /* EMP_TABLE_TEXT_SIZE bytes for each cell of each slot */

    void (*get_cell)(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data);
    void (*on_select)(lv_obj_t *table, uint32_t row, void *user_data);
} emp_table_t;

/* The minimum height of a row and of the header */
extern const emp_style_t emp_table_line_sizes[EMP_SIZE_COUNT];

/* --- emp_table_rows.c: the row widgets --- */

/* Makes row widgets until the body has count of them. */
emp_result_t emp_table_add_rows(emp_table_t *table, uint32_t count);

/* The number of rows, the height of the table or the height of a row changed: adds row widgets, keeps the first visible row
 * at its place, and calls emp_table_show_rows. */
void emp_table_fit_rows(emp_table_t *table, bool reload);

/* Gives each visible row a widget. With reload, it also reads the visible cells again. It allocates no memory. */
void emp_table_show_rows(emp_table_t *table, bool reload);

/* Returns the height of all rows in display pixels. */
int32_t emp_table_content_height(const emp_table_t *table);

/* Returns the largest height of one row. LVGL can scroll to the last row only if the rows are not higher. */
int32_t emp_table_row_height_max(const emp_table_t *table);

/* Changes the selection, but does not scroll and does not call the app. */
void emp_table_select(emp_table_t *table, uint32_t row);

/* Scrolls the smallest distance that makes the full row visible. */
void emp_table_scroll_to(const emp_table_t *table, uint32_t row);

/* The user selected a row. The app can delete the table in its callback, thus the caller must return after this call. */
void emp_table_choose(emp_table_t *table, uint32_t row);

/* --- emp_table_text.c: the texts --- */

/* Removes invalid UTF-8 bytes, and replaces each control character with a space. text has EMP_TABLE_TEXT_SIZE bytes and
 * needs no terminator. */
void emp_table_clean_text(char *text);

/* An event callback for LV_EVENT_GET_SELF_SIZE: the header and a row have space for a line of text. The user data is the
 * table. */
void emp_table_report_line(lv_event_t *event);

/* Draws the texts of the header or of a row for LV_EVENT_DRAW_POST. texts has EMP_TABLE_TEXT_SIZE bytes for each column.
 * LVGL reads them until the end of the frame. */
void emp_table_draw_line(lv_event_t *event, const emp_table_t *table, const char *texts);

#endif
