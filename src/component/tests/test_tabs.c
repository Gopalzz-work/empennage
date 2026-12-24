/* The descriptor of a tabs component: panels, copies, errors, states, size and scroll position. */

#include "tabs_checks.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stdio.h>
#include <string.h>

static char last_warning[EMP_LOG_MESSAGE_MAX];
static char last_error[EMP_LOG_MESSAGE_MAX];

static const emp_tab_t three_tabs[] = {{.text = "Route"}, {.text = "Fuel"}, {.text = "Weather"}};

static void record(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level == EMP_LOG_WARNING) {
        (void)snprintf(last_warning, sizeof(last_warning), "%s", message);
    } else if (level == EMP_LOG_ERROR) {
        (void)snprintf(last_error, sizeof(last_error), "%s", message);
    }
}

static lv_obj_t *add_tabs(const emp_tabs_desc_t *desc)
{
    lv_obj_t *tabs = emp_tabs_create(emp_test_screen(), desc);
    emp_check(tabs != NULL && emp_test_run(0) == EMP_OK, "the app creates tabs");
    return tabs;
}

static const char *text_of(const lv_obj_t *tabs, uint32_t index)
{
    return lv_label_get_text(lv_obj_get_child(tab_at(tabs, index), 0));
}

/* Only this panel is visible. */
static bool shows_panel(const lv_obj_t *tabs, uint32_t index, uint32_t count)
{
    bool correct = emp_tabs_selected(tabs) == index;
    for (uint32_t i = 0; i < count; i++) {
        correct = correct && lv_obj_is_hidden(emp_tabs_panel(tabs, i)) == (i != index);
    }
    return correct;
}

static void count_change(lv_obj_t *tabs, uint32_t index, void *user_data)
{
    (void)tabs;
    (void)index;
    unsigned int *changes = user_data;
    (*changes)++;
}

/* --- Create --- */

static void check_panels(void)
{
    unsigned int changes = 0;
    lv_obj_t *tabs = add_tabs(&(emp_tabs_desc_t){
        .tabs = three_tabs, .tab_count = 3, .selected = 1, .on_change = count_change, .user_data = &changes});
    emp_check(shows_panel(tabs, 1, 3), "the component shows only the panel of the selected tab");
    emp_check(emp_tabs_set_selected(tabs, 2) == EMP_OK && shows_panel(tabs, 2, 3), "the app selects a different tab");
    emp_check(emp_tabs_set_selected(tabs, 2) == EMP_OK && shows_panel(tabs, 2, 3), "the app selects the same tab");
    emp_check(changes == 0U, "the set function does not call the callback");
    emp_check(emp_tabs_panel(tabs, 3) == NULL && emp_tabs_panel(tabs, EMP_NO_INDEX) == NULL,
              "a wrong index has no panel");
    emp_check(emp_tabs_set_selected(tabs, 3) == EMP_ERROR_INVALID_ARGUMENT && shows_panel(tabs, 2, 3) &&
                  strstr(last_error, "index 3") != NULL,
              "a wrong index is an error, and the selected tab does not change");
    lv_obj_delete(tabs);
}

static void check_empty(void)
{
    lv_obj_t *tabs = add_tabs(NULL);
    emp_check(emp_tabs_selected(tabs) == EMP_NO_INDEX && emp_tabs_panel(tabs, 0) == NULL &&
                  emp_tabs_set_selected(tabs, 0) == EMP_ERROR_INVALID_ARGUMENT,
              "a component without a descriptor has no tabs");
    emp_check(lv_obj_has_state(tab_list(tabs), LV_STATE_DISABLED), "a list without tabs is no stop for the Tab key");
    lv_obj_delete(tabs);
}

static void check_copies(void)
{
    char text[] = "Route";
    char name[] = "Flight plan";
    emp_tab_t items[] = {{.text = text}, {.text = "Fuel"}};
    emp_style_t style = {.w = 50};
    lv_obj_t *tabs =
        add_tabs(&(emp_tabs_desc_t){.tabs = items, .tab_count = 2, .accessible_name = name, .style = &style});
    (void)memset(text, 'x', sizeof(text) - 1U);
    (void)memset(name, 'x', sizeof(name) - 1U);
    items[0].disabled = true;
    style.w = 10;
    emp_check(strcmp(text_of(tabs, 0), "Route") == 0 && strcmp(emp_accessibility_name(tabs), "Flight plan") == 0 &&
                  lv_obj_get_width(tabs) == 200 && !lv_obj_has_state(tab_at(tabs, 0), LV_STATE_DISABLED),
              "the component copies the tabs, the texts and the style");
    emp_check(emp_accessibility_role(tabs) == EMP_ROLE_TABS, "the component has its role");
    lv_obj_delete(tabs);
}

static bool has_look(const lv_obj_t *tabs, uint32_t index, uint32_t color, int32_t radius)
{
    const lv_obj_t *tab = tab_at(tabs, index);
    return (lv_color_to_u32(lv_obj_get_style_bg_color(tab, LV_PART_MAIN)) & 0xFFFFFFU) == color &&
           lv_obj_get_style_radius(tab, LV_PART_MAIN) == radius;
}

static void check_tab_styles(void)
{
    static const emp_style_t tab = {.bg = EMP_RGB(0x000001), .radius = EMP_RADIUS_XS};
    emp_style_t selected = {.bg = EMP_RGB(0x000002)};
    for (int variant = 0; variant < 2; variant++) {
        lv_obj_t *tabs = add_tabs(&(emp_tabs_desc_t){.tabs = three_tabs, .tab_count = 3, .tab_style = &tab,
                                                     .variant = (emp_tabs_variant_t)variant,
                                                     .selected_tab_style = &selected});
        selected.bg = (emp_color_t)EMP_RGB(0x000009); /* The component keeps a copy. */
        emp_check(emp_test_run(1000) == EMP_OK && has_look(tabs, 0, 2U, 2) && has_look(tabs, 1, 1U, 2),
                  "the selected tab and the other tabs have their own styles");
        emp_check(emp_tabs_set_selected(tabs, 2) == EMP_OK && emp_test_run(1000) == EMP_OK &&
                      has_look(tabs, 0, 1U, 2) && has_look(tabs, 2, 2U, 2),
                  "the style of the selected tab moves with the selection");
        selected.bg = (emp_color_t)EMP_RGB(0x000002);
        lv_obj_delete(tabs);
    }
}

static void check_errors(void)
{
    static const emp_style_t wrong = {.name = "wrong", .pad = -1};
    static const struct {
        emp_tabs_desc_t desc;
        const char *word;
    } cases[] = {
        {{.variant = (emp_tabs_variant_t)2}, "variant"},
        {{.size = (emp_size_t)3}, "size"},
        {{.tab_count = 1}, "tabs is NULL"},
        {{.tabs = three_tabs, .tab_count = 3, .selected = 3}, "selected"},
        {{.selected = 1}, "selected"},
        {{.tabs = three_tabs, .tab_count = 3, .style = &wrong}, "wrong"},
        {{.tabs = three_tabs, .tab_count = 3, .tab_style = &wrong}, "wrong"},
        {{.tabs = three_tabs, .tab_count = 3, .selected_tab_style = &wrong}, "wrong"},
    };
    lv_obj_t *screen = emp_test_screen();
    emp_check(emp_tabs_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "tabs need a parent");
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        last_error[0] = '\0';
        emp_check(emp_tabs_create(screen, &cases[i].desc) == NULL && emp_last_error() == EMP_ERROR_INVALID_ARGUMENT &&
                      strstr(last_error, cases[i].word) != NULL,
                  "a wrong descriptor is an error, and the log names the cause");
    }
    emp_check(emp_tabs_create(screen, &(emp_tabs_desc_t){.tabs = three_tabs, .tab_count = UINT32_MAX}) == NULL &&
                  emp_last_error() == EMP_ERROR_LIMIT_REACHED && strstr(last_error, "tab_count") != NULL,
              "too many tabs are an error");
    emp_check(lv_obj_get_child_count(screen) == 0U, "after an error, there is no new widget");

    lv_obj_t *button = emp_button_create(screen, NULL);
    emp_check(emp_tabs_set_selected(button, 0) == EMP_ERROR_INVALID_ARGUMENT && emp_tabs_selected(button) == EMP_NO_INDEX &&
                  emp_tabs_panel(button, 0) == NULL,
              "a different component is an error");
    lv_obj_delete(button);
}

static void check_warnings(void)
{
    last_warning[0] = '\0';
    lv_obj_t *tabs = add_tabs(&(emp_tabs_desc_t){.tabs = three_tabs, .tab_count = 3, .accessible_name = "Plan"});
    emp_check(last_warning[0] == '\0', "tabs with names cause no warning");
    lv_obj_delete(tabs);
    tabs = add_tabs(&(emp_tabs_desc_t){.tabs = three_tabs, .tab_count = 3});
    emp_check(strstr(last_warning, "accessible_name") != NULL, "a component without a name is a warning");
    lv_obj_delete(tabs);
    tabs = add_tabs(&(emp_tabs_desc_t){.tabs = &(emp_tab_t){0}, .tab_count = 1, .accessible_name = "Plan"});
    emp_check(strstr(last_warning, "Tab 0") != NULL, "a tab without a text is a warning");
    lv_obj_delete(tabs);
}

/* --- States --- */

static void check_disabled(void)
{
    static const emp_tab_t items[] = {{.text = "Route"}, {.text = "Fuel", .disabled = true}};
    lv_obj_t *tabs = add_tabs(&(emp_tabs_desc_t){.tabs = items, .tab_count = 2});
    lv_obj_t *input = emp_button_create(emp_tabs_panel(tabs, 0), NULL);
    lv_obj_set_state(tabs, LV_STATE_DISABLED, true);
    emp_check(lv_obj_has_state(tab_list(tabs), LV_STATE_DISABLED) &&
                  lv_obj_has_state(tab_at(tabs, 0), LV_STATE_DISABLED) && !lv_obj_has_state(input, LV_STATE_DISABLED),
              "a disabled component disables its tab list, but not the widgets in the panels");
    emp_check(emp_tabs_set_selected(tabs, 1) == EMP_OK && shows_panel(tabs, 1, 2),
              "the app can select a disabled tab of a disabled component");
    lv_obj_set_state(tabs, LV_STATE_DISABLED, false);
    emp_check(!lv_obj_has_state(tab_list(tabs), LV_STATE_DISABLED) &&
                  !lv_obj_has_state(tab_at(tabs, 0), LV_STATE_DISABLED) &&
                  lv_obj_has_state(tab_at(tabs, 1), LV_STATE_DISABLED),
              "after that, only the disabled tab stays disabled");
    lv_obj_delete(tabs);
}

/* An app can delete the widgets of a component. */
static void check_deleted_parts(void)
{
    const emp_tabs_desc_t desc = {.tabs = three_tabs, .tab_count = 3};
    lv_obj_t *tabs = add_tabs(&desc);
    lv_obj_delete(emp_tabs_panel(tabs, 1));
    lv_obj_delete(tab_at(tabs, 2));
    emp_check(emp_tabs_panel(tabs, 1) == NULL && emp_tabs_set_selected(tabs, 1) == EMP_OK &&
                  emp_tabs_set_selected(tabs, 2) == EMP_OK && emp_tabs_selected(tabs) == 2U,
              "the app can delete a panel and a tab");
    lv_obj_clean(tabs);
    lv_obj_set_state(tabs, LV_STATE_DISABLED, true);
    emp_check(emp_tabs_panel(tabs, 0) == NULL && emp_tabs_set_selected(tabs, 0) == EMP_OK &&
                  emp_test_run(20) == EMP_OK,
              "the app can delete all children of the component");
    lv_obj_delete(tabs);
}

/* --- Size --- */

static void check_sizes(void)
{
    static const struct {
        emp_size_t size;
        int32_t height;
    } sizes[] = {{EMP_SIZE_SM, 32}, {EMP_SIZE_MD, 36}, {EMP_SIZE_LG, 44}};
    static const emp_tab_t narrow[] = {{.text = "i"}, {.text = ""}};
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        for (int variant = 0; variant < 2; variant++) {
            lv_obj_t *tabs = add_tabs(&(emp_tabs_desc_t){.tabs = narrow,
                                                         .tab_count = 2,
                                                         .size = sizes[i].size,
                                                         .variant = (emp_tabs_variant_t)variant});
            emp_check(lv_obj_get_height(tab_at(tabs, 0)) == sizes[i].height &&
                          lv_obj_get_width(tab_at(tabs, 0)) >= 24 && lv_obj_get_width(tab_at(tabs, 1)) >= 24,
                      "each size has its height, and each tab is a target of 24 pixels or more");
            lv_obj_delete(tabs);
        }
    }
}

static void check_panel_size(void)
{
    static const emp_style_t fixed = {.h = 50, .w = 60};
    static const emp_style_t fill = {.grow = 1};
    static const emp_style_t box = {.w = 10, .h = 20};
    lv_obj_t *tabs = add_tabs(&(emp_tabs_desc_t){.tabs = three_tabs, .tab_count = 3});
    lv_obj_t *content = lv_obj_create(emp_tabs_panel(tabs, 0));
    lv_obj_remove_style_all(content);
    emp_check(emp_style_apply(content, &box) == EMP_OK && emp_test_run(0) == EMP_OK, "the app adds content");
    /* 36 for the tabs, 1 for the line and 16 for the space */
    emp_check(lv_obj_get_width(tabs) == 320 && lv_obj_get_height(tabs) == 53 + 80,
              "the component has the width of its parent and the height of its content");
    lv_obj_delete(tabs);

    tabs = add_tabs(&(emp_tabs_desc_t){.tabs = three_tabs, .tab_count = 3, .style = &fixed});
    lv_obj_t *panel = emp_tabs_panel(tabs, 0);
    emp_check(emp_style_apply(panel, &fill) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  lv_obj_get_width(panel) == 240 && lv_obj_get_height(panel) == 200 - 53,
              "a panel with grow fills a component with a fixed height");
    lv_obj_delete(tabs);
}

/* --- Scroll --- */

enum { MANY = 12 };

static bool is_fully_visible(const lv_obj_t *tabs, uint32_t index)
{
    lv_area_t list;
    lv_area_t tab;
    lv_obj_get_coords(tab_list(tabs), &list);
    lv_obj_get_coords(tab_at(tabs, index), &tab);
    return tab.x1 >= list.x1 && tab.x2 <= list.x2;
}

static void check_scroll(emp_tabs_variant_t variant)
{
    emp_tab_t items[MANY];
    for (size_t i = 0; i < MANY; i++) {
        items[i] = (emp_tab_t){.text = "Waypoint"};
    }
    lv_obj_t *tabs =
        add_tabs(&(emp_tabs_desc_t){.tabs = items, .tab_count = MANY, .selected = 8, .variant = variant});
    emp_check(is_fully_visible(tabs, 8) && !is_fully_visible(tabs, 0), "at the start, the selected tab is visible");
    emp_check(emp_tabs_set_selected(tabs, 0) == EMP_OK && is_fully_visible(tabs, 0) &&
                  emp_tabs_set_selected(tabs, MANY - 1) == EMP_OK && is_fully_visible(tabs, MANY - 1),
              "the list scrolls to the tab that the app selects");

    emp_check(emp_test_resize(150, 240) == EMP_OK && emp_test_run(0) == EMP_OK && is_fully_visible(tabs, MANY - 1),
              "the selected tab stays visible in a smaller window");
    emp_check(emp_test_set_scale(2.0f) == EMP_OK && emp_test_run(0) == EMP_OK && is_fully_visible(tabs, MANY - 1),
              "the selected tab stays visible at a different display scale");
    emp_check(emp_test_set_scale(1.0f) == EMP_OK && emp_test_resize(2000, 240) == EMP_OK &&
                  emp_test_run(0) == EMP_OK && is_fully_visible(tabs, 0) && is_fully_visible(tabs, MANY - 1),
              "in a large window, all tabs are visible");
    emp_check(emp_test_resize(320, 240) == EMP_OK && emp_test_run(0) == EMP_OK, "the window has its old size");

    /* The user looks at other tabs. */
    emp_check(emp_test_mouse_move(100, 15) == EMP_OK, "the mouse is above the tab list");
    lv_obj_scroll_to_x(tab_list(tabs), 0, LV_ANIM_OFF);
    emp_check(emp_test_mouse_move(20, 15) == EMP_OK && emp_test_run(1000) == EMP_OK && is_fully_visible(tabs, 0),
              "a hover does not scroll the list back");
    lv_obj_delete(tabs);
}

/* The size of a hidden panel can be unknown until it is visible. */
static void check_nested_scroll(void)
{
    emp_tab_t items[MANY];
    for (size_t i = 0; i < MANY; i++) {
        items[i] = (emp_tab_t){.text = "Waypoint"};
    }
    lv_obj_t *outer = add_tabs(&(emp_tabs_desc_t){.tabs = three_tabs, .tab_count = 3});
    lv_obj_t *inner =
        emp_tabs_create(emp_tabs_panel(outer, 1), &(emp_tabs_desc_t){.tabs = items, .tab_count = MANY});
    emp_check(inner != NULL && emp_tabs_set_selected(inner, 9) == EMP_OK && emp_test_run(20) == EMP_OK &&
                  emp_tabs_set_selected(outer, 1) == EMP_OK && emp_test_run(20) == EMP_OK &&
                  lv_obj_get_width(inner) == 320 && is_fully_visible(inner, 9),
              "tabs in a hidden panel show their selected tab later");
    lv_obj_delete(outer);
}

int main(void)
{
    emp_check(emp_tabs_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_NOT_STARTED,
              "tabs need a running app");
    emp_log_set(record, NULL);
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_panels();
    check_empty();
    check_copies();
    check_tab_styles();
    check_errors();
    check_warnings();
    check_disabled();
    check_deleted_parts();
    check_sizes();
    check_panel_size();
    check_scroll(EMP_TABS_UNDERLINE);
    check_scroll(EMP_TABS_PILL);
    check_nested_scroll();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_check(emp_tabs_set_selected(NULL, 0) == EMP_ERROR_NOT_STARTED, "a set function needs a running app");
    return emp_check_exit_code();
}
