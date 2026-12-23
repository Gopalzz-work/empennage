#include "gallery.h"
#include "gallery_tools.h"

static const char *const variants[] = {[EMP_TABS_UNDERLINE] = "Underline", [EMP_TABS_PILL] = "Pill"};

/* The mouse is over one tab and not over the full component. The list of the tabs is the first child, and its children are
 * the tabs. */
static void copy_states(lv_event_t *event)
{
    const lv_obj_t *tabs = lv_event_get_current_target_obj(event);
    const lv_state_t states = lv_obj_get_state(tabs);
    lv_obj_t *list = lv_obj_get_child(tabs, 0);
    lv_obj_add_state(list, (lv_state_t)(states & (LV_STATE_FOCUSED | LV_STATE_FOCUS_KEY)));
    for (int32_t i = 0; i < (int32_t)lv_obj_get_child_count(list); i++) {
        lv_obj_add_state(lv_obj_get_child(list, i), (lv_state_t)(states & (LV_STATE_HOVERED | LV_STATE_PRESSED)));
    }
}

static lv_obj_t *create(lv_obj_t *parent, size_t variant, emp_size_t size)
{
    static const emp_tab_t items[] = {{.text = "Route"}, {.text = "Fuel"}, {.text = "Crew", .disabled = true}};
    static const emp_style_t style = {.w = 60};
    lv_obj_t *tabs = emp_tabs_create(parent, &(emp_tabs_desc_t){.tabs = items,
                                                                .tab_count = 3,
                                                                .variant = (emp_tabs_variant_t)variant,
                                                                .size = size,
                                                                .style = &style,
                                                                .accessible_name = "Flight"});
    bool added = tabs != NULL && lv_obj_add_event_cb(tabs, copy_states, LV_EVENT_STATE_CHANGED, NULL) != NULL;
    for (uint32_t i = 0; i < 3U && added; i++) {
        added = emp_label_create(emp_tabs_panel(tabs, i), &(emp_label_desc_t){.text = items[i].text}) != NULL;
    }
    return added ? tabs : NULL;
}

static bool build(lv_obj_t *page)
{
    return gallery_add_states(page, variants[EMP_TABS_UNDERLINE], create, EMP_TABS_UNDERLINE) &&
           gallery_add_states(page, variants[EMP_TABS_PILL], create, EMP_TABS_PILL);
}

const gallery_page_t gallery_page_tabs = {
    .name = "tabs",
    .title = "Tabs",
    .text = "Shows one of several panels. The left and right arrow keys select a tab. The third tab is always disabled.",
    .build = build,
};
