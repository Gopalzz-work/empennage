/* The tabs component. */

#ifndef EMPENNAGE_TABS_H
#define EMPENNAGE_TABS_H

#include <empennage/component.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum emp_tabs_variant {
    EMP_TABS_UNDERLINE = 0,
    EMP_TABS_PILL
} emp_tabs_variant_t;

typedef struct emp_tab {
    const char *text;
    bool disabled; /* The user cannot select this tab, and it cannot have the focus. */
} emp_tab_t;

typedef struct emp_tabs_desc {
    const emp_tab_t *tabs;
    uint32_t tab_count;
    uint32_t selected;
    emp_tabs_variant_t variant;
    emp_size_t size;

    /* The user selected a tab. */
    void (*on_change)(lv_obj_t *tabs, uint32_t index, void *user_data);

    const emp_style_t *style;
    const char *accessible_name;
    void *user_data;
} emp_tabs_desc_t;

/* Makes the tab list and one panel for each tab. component.h has the rules for all create functions. */
lv_obj_t *emp_tabs_create(lv_obj_t *parent, const emp_tabs_desc_t *desc);

/* Returns the parent for the content of one tab. The component shows only the panel of the selected tab.
 * Returns NULL if the index is not valid. */
lv_obj_t *emp_tabs_panel(const lv_obj_t *tabs, uint32_t index);

/* Selects a tab, also a disabled one. */
emp_result_t emp_tabs_set_selected(lv_obj_t *tabs, uint32_t index);

/* Returns the index of the selected tab. */
uint32_t emp_tabs_selected(const lv_obj_t *tabs);

#ifdef __cplusplus
}
#endif

#endif
