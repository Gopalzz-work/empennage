/* The table component. Only the visible rows have widgets, thus the number of rows can be large. */

#ifndef EMPENNAGE_TABLE_H
#define EMPENNAGE_TABLE_H

#include <empennage/component.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct emp_table_column {
    const char *title;
    float width;       /* spacing steps. 0: an equal share of the free width */
    emp_align_t align; /* EMP_START, EMP_CENTER or EMP_END. Not set: EMP_START */
} emp_table_column_t;

typedef struct emp_table_desc {
    const emp_table_column_t *columns;
    uint32_t column_count;
    uint32_t row_count;
    emp_size_t size;

    /* Writes the text of one cell to text, as UTF-8 with a terminator. size is the number of bytes in text. The table
     * calls it only for visible cells, and it does not keep the texts of other cells. The function must not change
     * the UI. */
    void (*get_cell)(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data);

    /* The user selected a row with the mouse, touch or a key. */
    void (*on_select)(lv_obj_t *table, uint32_t row, void *user_data);

    const emp_style_t *style;
    const char *accessible_name;
    void *user_data;
} emp_table_desc_t;

/* Makes a table. At the start, no row is selected. emp_last_error returns EMP_ERROR_INVALID_ARGUMENT if get_cell is NULL. */
lv_obj_t *emp_table_create(lv_obj_t *parent, const emp_table_desc_t *desc);

/* Sets the number of rows and reads all visible cells again. Call it after each change of the data. */
emp_result_t emp_table_update(lv_obj_t *table, uint32_t row_count);

/* Selects a row and scrolls until it is visible. EMP_NO_INDEX removes the selection. */
emp_result_t emp_table_set_selected(lv_obj_t *table, uint32_t row);

/* Returns EMP_NO_INDEX if no row is selected. */
uint32_t emp_table_selected(const lv_obj_t *table);

#ifdef __cplusplus
}
#endif

#endif
