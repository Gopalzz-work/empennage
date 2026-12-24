/* Finds the parts of a tabs component. The first child is the tab list, and each child of the list is a tab. */

#ifndef EMP_TABS_CHECKS_H
#define EMP_TABS_CHECKS_H

#include <lvgl.h>
#include <stdint.h>

static inline lv_obj_t *tab_list(const lv_obj_t *tabs)
{
    return lv_obj_get_child(tabs, 0);
}

static inline lv_obj_t *tab_at(const lv_obj_t *tabs, uint32_t index)
{
    return lv_obj_get_child(tab_list(tabs), (int32_t)index);
}

#endif
