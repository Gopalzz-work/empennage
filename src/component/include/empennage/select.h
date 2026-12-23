/* The select component: one value from a list that opens above the UI. */

#ifndef EMPENNAGE_SELECT_H
#define EMPENNAGE_SELECT_H

#include <empennage/component.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct emp_select_desc {
    const char *const *items; /* the texts of the items */
    uint32_t item_count;
    uint32_t selected;       /* the first selected item. The component ignores it if placeholder is set. */
    const char *placeholder; /* If it is set, no item is selected at the start, and the component shows this text. */
    emp_size_t size;
    bool disabled;

    /* The user selected an item. */
    void (*on_change)(lv_obj_t *select, uint32_t index, void *user_data);

    const emp_style_t *style;
    const char *accessible_name;
    void *user_data;
} emp_select_desc_t;

/* Makes a select component. component.h has the rules for all create functions. */
lv_obj_t *emp_select_create(lv_obj_t *parent, const emp_select_desc_t *desc);

/* EMP_NO_INDEX removes the selection. */
emp_result_t emp_select_set_selected(lv_obj_t *select, uint32_t index);

/* Returns EMP_NO_INDEX if no item is selected. */
uint32_t emp_select_selected(const lv_obj_t *select);

#ifdef __cplusplus
}
#endif

#endif
