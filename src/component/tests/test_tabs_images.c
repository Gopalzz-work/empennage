/* Golden images of the tabs: each variant, state and size, and a list that scrolls, in both themes. */

#include "state_table.h"
#include "tabs_checks.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

static const char *const variants[] = {[EMP_TABS_UNDERLINE] = "underline", [EMP_TABS_PILL] = "pill"};

/* The table sets the states of the component. This function copies them to the selected tab and to the other one, thus
 * the image shows both. */
static void copy_states(lv_event_t *event)
{
    const lv_obj_t *tabs = lv_event_get_current_target_obj(event);
    for (uint32_t i = 0; i < 2U; i++) {
        lv_obj_add_state(tab_at(tabs, i), lv_obj_get_state(tabs));
    }
}

static lv_obj_t *create(lv_obj_t *parent, size_t row, emp_size_t size, bool disabled)
{
    static const emp_tab_t items[] = {{.text = "One"}, {.text = "Two"}};
    static const emp_style_t style = {.w = 35};
    (void)disabled; /* The table also sets the state. */
    lv_obj_t *tabs = emp_tabs_create(parent, &(emp_tabs_desc_t){.tabs = items,
                                                               .tab_count = 2,
                                                               .variant = (emp_tabs_variant_t)row,
                                                               .size = size,
                                                               .style = &style,
                                                               .accessible_name = "Tabs"});
    emp_check(tabs != NULL && lv_obj_add_event_cb(tabs, copy_states, LV_EVENT_STATE_CHANGED, NULL) != NULL,
              "the table creates tabs");
    return tabs;
}

/* One disabled tab, and more tabs than the window has space for */
static void check_window(void)
{
    static const emp_tab_t items[] = {{.text = "Route"},    {.text = "Fuel"},  {.text = "Weather", .disabled = true},
                                      {.text = "Aircraft"}, {.text = "Notes"}, {.text = "History"}};
    static const emp_style_t page = {.flow = EMP_COLUMN, .gap = 6, .pad = 4};
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 220}) == EMP_OK &&
                  emp_style_apply(emp_test_screen(), &page) == EMP_OK,
              "the test app starts");
    lv_obj_t *tabs[2];
    for (size_t i = 0; i < 2U; i++) {
        tabs[i] = emp_tabs_create(emp_test_screen(), &(emp_tabs_desc_t){.tabs = items,
                                                                       .tab_count = 6,
                                                                       .selected = 3,
                                                                       .variant = (emp_tabs_variant_t)i,
                                                                       .accessible_name = "Tabs"});
        emp_check(tabs[i] != NULL && emp_label_create(emp_tabs_panel(tabs[i], 3),
                                                      &(emp_label_desc_t){.text = "Selected panel"}) != NULL,
                  "the app creates tabs with a panel");
    }
    lv_group_focus_obj(tab_list(tabs[0]));
    emp_check(emp_test_run(20) == EMP_OK, "the app shows the tabs");
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && emp_test_run(1000) == EMP_OK, "the user presses Tab");
    emp_check_image("tabs_window_light");
    emp_check(emp_theme_set(&emp_theme_dark) == EMP_OK && emp_test_run(1000) == EMP_OK, "the app uses the dark theme");
    emp_check_image("tabs_window_dark");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}

int main(void)
{
    check_state_table(&(state_table_t){
        .name = "tabs",
        .rows = variants,
        .row_count = sizeof(variants) / sizeof(variants[0]),
        .column_width = 156,
        .row_height = 64,
        .create = create,
    });
    check_window();
    return emp_check_exit_code();
}
