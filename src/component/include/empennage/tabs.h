/* The tabs component: a list of tabs, and one panel for each tab. The user sees only the panel of the selected tab.
 *
 * The user selects a tab with the mouse, a touch or the keyboard. For the Tab key, the tab list is one stop, and the
 * widgets in the panel of the selected tab come next. While the tab list has the focus:
 * - The left and right arrow keys select the previous and the next tab that is not disabled. After the last tab comes
 *   the first one, and before the first tab comes the last one.
 * - Home and End select the first and the last tab that is not disabled.
 * - If the app selected a disabled tab, the next tab that is not disabled shows the focus. Enter and Space select it.
 *
 * If the window has no space for all tabs, the tab list scrolls. The selected tab becomes visible.
 *
 * A disabled component has a disabled tab list. The widgets in the panels do not change.
 *
 * The first child of the component is the tab list. To give it the focus, use
 * lv_group_focus_obj(lv_obj_get_child(tabs, 0)). */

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
    uint32_t tab_count; /* up to EMP_TABS_MAX */
    uint32_t selected; /* It must be less than tab_count. It can be a disabled tab. */
    emp_tabs_variant_t variant;
    emp_size_t size;

    /* The user selected a different tab. The component shows the new panel already. The callback can add widgets to the
     * panel, or delete the component. */
    void (*on_change)(lv_obj_t *tabs, uint32_t index, void *user_data);

    const emp_style_t *style;              /* for the component, but not for the tabs */
    const emp_style_t *tab_style;          /* for each tab in the tab list */
    const emp_style_t *selected_tab_style; /* for the selected tab. It is stronger than tab_style. */
    const char *accessible_name;
    void *user_data;
} emp_tabs_desc_t;

/* Makes the tab list and one panel for each tab. component.h has the rules for all create functions. The component has
 * the width of its parent and the height of its content. The style of the variant for the selected tab is stronger than
 * tab_style. For example, a different text_color of the selected tab needs selected_tab_style. */
lv_obj_t *emp_tabs_create(lv_obj_t *parent, const emp_tabs_desc_t *desc);

/* Returns the parent for the content of one tab. The component shows only the panel of the selected tab.
 * Returns NULL if the index is not valid. A panel has the width of the component and the height of its content. An app can
 * apply a style to it, for example with flow, or with grow = 1 if the component has a fixed height. Do not hide or show a
 * panel. */
lv_obj_t *emp_tabs_panel(const lv_obj_t *tabs, uint32_t index);

/* Selects a tab, also a disabled one. It does not call on_change. */
emp_result_t emp_tabs_set_selected(lv_obj_t *tabs, uint32_t index);

/* Returns the index of the selected tab, or EMP_NO_INDEX if the component has no tabs. */
uint32_t emp_tabs_selected(const lv_obj_t *tabs);

#ifdef __cplusplus
}
#endif

#endif
