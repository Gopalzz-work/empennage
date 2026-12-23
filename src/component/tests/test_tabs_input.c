/* The user selects a tab with each kind of input, and the callback can delete or change the component. */

#include "tabs_checks.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>
#include <stdint.h>

typedef struct app {
    unsigned int changes;
    lv_obj_t *changed;
    uint32_t index; /* the value that the callback received */
    emp_window_t *window;
} app_t;

typedef void (*change_t)(lv_obj_t *tabs, uint32_t index, void *user_data);

/* The first, the third and the last tab are disabled. */
static const emp_tab_t gaps[] = {
    {.text = "A", .disabled = true}, {.text = "B"}, {.text = "C", .disabled = true},
    {.text = "D"},                   {.text = "E"}, {.text = "F", .disabled = true},
};

static const emp_tab_t pair[] = {{.text = "One"}, {.text = "Two"}};

static void count_change(lv_obj_t *tabs, uint32_t index, void *user_data)
{
    app_t *app = user_data;
    app->changes++;
    app->changed = tabs;
    app->index = index;
    emp_check(emp_tabs_selected(tabs) == index && !lv_obj_is_hidden(emp_tabs_panel(tabs, index)),
              "the component shows the new panel before the callback runs");
}

static lv_obj_t *add_pair(lv_obj_t *parent, change_t on_change, app_t *app)
{
    lv_obj_t *tabs = emp_tabs_create(parent, &(emp_tabs_desc_t){.tabs = pair,
                                                                .tab_count = 2,
                                                                .on_change = on_change,
                                                                .accessible_name = "Pair",
                                                                .user_data = app});
    emp_check(tabs != NULL && emp_test_run(0) == EMP_OK, "the app creates tabs");
    return tabs;
}

static lv_obj_t *add_gaps(uint32_t selected, app_t *app)
{
    lv_obj_t *tabs = emp_tabs_create(emp_test_screen(), &(emp_tabs_desc_t){.tabs = gaps,
                                                                          .tab_count = 6,
                                                                          .selected = selected,
                                                                          .on_change = count_change,
                                                                          .accessible_name = "Gaps",
                                                                          .user_data = app});
    emp_check(tabs != NULL && emp_test_run(0) == EMP_OK, "the app creates tabs");
    return tabs;
}

static bool has_focus(const lv_obj_t *widget)
{
    return lv_obj_has_state(widget, LV_STATE_FOCUSED);
}

/* Only this tab shows the ring. */
static bool shows_ring(const lv_obj_t *tabs, uint32_t index, uint32_t count)
{
    bool correct = true;
    for (uint32_t i = 0; i < count; i++) {
        correct = correct && lv_obj_has_state(tab_at(tabs, i), LV_STATE_FOCUS_KEY) == (i == index);
    }
    return correct;
}

static bool press(uint32_t key)
{
    return emp_test_key(key, 0) == EMP_OK && emp_test_run(20) == EMP_OK;
}

/* --- Mouse and touch --- */

static void check_pointer(void)
{
    app_t app = {0};
    lv_obj_t *tabs = add_pair(emp_test_screen(), count_change, &app);
    emp_check(emp_test_click(tab_at(tabs, 1)) == EMP_OK && app.changes == 1U && app.changed == tabs && app.index == 1U,
              "a click selects a tab, and the callback gets its index");
    emp_check(has_focus(tab_list(tabs)) && shows_ring(tabs, EMP_NO_INDEX, 2),
              "a click gives the focus to the tab list, but shows no ring");
    emp_check(emp_test_click(tab_at(tabs, 1)) == EMP_OK && app.changes == 1U,
              "a click on the selected tab does not call the callback");
    emp_check(emp_test_touch(1, true, 10, 10) == EMP_OK && emp_test_touch(1, false, 10, 10) == EMP_OK &&
                  app.changes == 2U && app.index == 0U,
              "a finger selects a tab");

    emp_check(emp_test_mouse_move(80, 10) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_move(80, 200) == EMP_OK && emp_test_mouse_button(false) == EMP_OK && app.changes == 2U,
              "a release outside of the tab selects nothing");
    lv_obj_delete(tabs);

    app.changes = 0;
    tabs = add_gaps(1, &app);
    emp_check(emp_test_click(tab_at(tabs, 2)) == EMP_OK && app.changes == 0U && emp_tabs_selected(tabs) == 1U,
              "a click on a disabled tab has no effect");
    lv_obj_set_state(tabs, LV_STATE_DISABLED, true);
    emp_check(emp_test_click(tab_at(tabs, 3)) == EMP_OK && app.changes == 0U && emp_tabs_selected(tabs) == 1U,
              "a click on a disabled component has no effect");
    lv_obj_delete(tabs);
}

/* --- Keys --- */

static void check_arrows(void)
{
    app_t app = {0};
    lv_obj_t *tabs = add_gaps(1, &app);
    lv_group_focus_obj(tab_list(tabs));
    static const struct {
        uint32_t key;
        uint32_t index;
    } steps[] = {
        {LV_KEY_RIGHT, 3}, {LV_KEY_RIGHT, 4}, {LV_KEY_RIGHT, 1}, {LV_KEY_LEFT, 4},
        {LV_KEY_LEFT, 3},  {LV_KEY_LEFT, 1},  {LV_KEY_END, 4},   {LV_KEY_HOME, 1},
    };
    for (size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
        app.changes = 0;
        emp_check(press(steps[i].key) && app.changes == 1U && app.index == steps[i].index &&
                      shows_ring(tabs, steps[i].index, 6),
                  "a key selects the next tab that is not disabled, and the tab shows the ring");
    }
    app.changes = 0;
    emp_check(press(LV_KEY_HOME) && press(LV_KEY_UP) && press(LV_KEY_DOWN) && press(LV_KEY_ENTER) &&
                  emp_test_text(" a") == EMP_OK && app.changes == 0U && emp_tabs_selected(tabs) == 1U,
              "a key that does not change the selected tab does not call the callback");
    lv_obj_set_state(tabs, LV_STATE_DISABLED, true);
    emp_check(press(LV_KEY_RIGHT) && press(LV_KEY_END) && app.changes == 0U, "a disabled component ignores the keys");
    lv_obj_delete(tabs);

    static const emp_tab_t single[] = {{.text = "A", .disabled = true}, {.text = "B"}};
    tabs = emp_tabs_create(emp_test_screen(), &(emp_tabs_desc_t){.tabs = single,
                                                                .tab_count = 2,
                                                                .selected = 1,
                                                                .on_change = count_change,
                                                                .accessible_name = "Single",
                                                                .user_data = &app});
    lv_group_focus_obj(tab_list(tabs));
    emp_check(press(LV_KEY_RIGHT) && press(LV_KEY_LEFT) && app.changes == 0U, "one enabled tab stays selected");
    lv_obj_delete(tabs);
}

/* A disabled tab cannot have the focus, but the app can select it. */
static void check_disabled_selected(void)
{
    app_t app = {0};
    lv_obj_t *tabs = add_gaps(2, &app);
    lv_group_focus_obj(tab_list(tabs));
    emp_check(!has_focus(tab_at(tabs, 2)) && has_focus(tab_at(tabs, 3)),
              "the tab after the disabled selected tab has the focus");
    emp_check(emp_test_text(" ") == EMP_OK && app.changes == 1U && app.index == 3U, "Space selects the tab with the focus");
    emp_check(emp_tabs_set_selected(tabs, 5) == EMP_OK && has_focus(tab_at(tabs, 1)) && press(LV_KEY_ENTER) &&
                  app.changes == 2U && app.index == 1U,
              "after the last tab comes the first one, and Enter selects it");
    emp_check(emp_tabs_set_selected(tabs, 2) == EMP_OK && press(LV_KEY_LEFT) && app.index == 1U && app.changes == 3U,
              "an arrow key starts at the tab with the focus");
    lv_obj_delete(tabs);
}

/* --- Focus --- */

static lv_obj_t *add_button(lv_obj_t *parent, int32_t y)
{
    lv_obj_t *button = emp_button_create(parent, &(emp_button_desc_t){.text = "Button"});
    emp_check(button != NULL, "the app creates a button");
    lv_obj_set_pos(button, 0, y);
    return button;
}

static void check_tab_key(void)
{
    app_t app = {0};
    lv_obj_t *before = add_button(emp_test_screen(), 180);
    lv_obj_t *tabs = add_pair(emp_test_screen(), count_change, &app);
    lv_obj_t *after = add_button(emp_test_screen(), 210);
    /* The second panel gets its button first: only the panel decides. */
    lv_obj_t *hidden = add_button(emp_tabs_panel(tabs, 1), 0);
    lv_obj_t *shown = add_button(emp_tabs_panel(tabs, 0), 0);
    lv_group_focus_obj(before);
    emp_check(press(LV_KEY_NEXT) && has_focus(tab_list(tabs)) && shows_ring(tabs, 0, 2),
              "Tab goes to the tab list, and the selected tab shows the ring");
    emp_check(press(LV_KEY_NEXT) && has_focus(after) && shows_ring(tabs, EMP_NO_INDEX, 2),
              "the tab list is one stop for the Tab key");
    emp_check(press(LV_KEY_NEXT) && has_focus(shown) && !has_focus(hidden), "Tab skips the widgets of a hidden panel");
    lv_group_focus_obj(tab_list(tabs));
    emp_check(press(LV_KEY_RIGHT) && press(LV_KEY_NEXT) && press(LV_KEY_NEXT) && has_focus(hidden),
              "Tab goes to the widgets of the new panel");
    emp_check(press(LV_KEY_NEXT) && !has_focus(shown), "Tab skips the widgets of the old panel");
    lv_obj_clean(emp_test_screen());

    before = add_button(emp_test_screen(), 180);
    static const emp_tab_t disabled[] = {{.text = "A", .disabled = true}};
    tabs = emp_tabs_create(emp_test_screen(),
                           &(emp_tabs_desc_t){.tabs = disabled, .tab_count = 1, .accessible_name = "Disabled"});
    after = add_button(emp_test_screen(), 210);
    lv_group_focus_obj(before);
    emp_check(press(LV_KEY_NEXT) && has_focus(after) && !has_focus(tab_at(tabs, 0)),
              "Tab skips a list in which all tabs are disabled");
    lv_obj_clean(emp_test_screen());
}

static void count_event(lv_event_t *event)
{
    unsigned int *count = lv_event_get_user_data(event);
    (*count)++;
}

/* The button of the hidden panel is at the same position as the button of the visible panel. */
static void check_hidden_panel(void)
{
    app_t app = {0};
    lv_obj_t *tabs = add_pair(emp_test_screen(), count_change, &app);
    lv_obj_t *shown = add_button(emp_tabs_panel(tabs, 0), 0);
    lv_obj_t *hidden = add_button(emp_tabs_panel(tabs, 1), 0);
    unsigned int events = 0;
    static const lv_event_code_t codes[] = {LV_EVENT_PRESSED, LV_EVENT_CLICKED, LV_EVENT_KEY, LV_EVENT_FOCUSED,
                                            LV_EVENT_HOVER_OVER};
    emp_check(emp_test_click(tab_at(tabs, 1)) == EMP_OK && emp_test_run(0) == EMP_OK && emp_test_click(hidden) == EMP_OK &&
                  has_focus(hidden) && emp_test_click(tab_at(tabs, 0)) == EMP_OK && emp_test_run(0) == EMP_OK,
              "the user uses a button and then selects a different panel");
    emp_check(!has_focus(hidden) && has_focus(tab_list(tabs)), "the button in the hidden panel lost the focus");
    for (size_t i = 0; i < sizeof(codes) / sizeof(codes[0]); i++) {
        emp_check(lv_obj_add_event_cb(hidden, count_event, codes[i], &events) != NULL, "the test counts the events");
    }
    lv_area_t area;
    lv_obj_get_coords(shown, &area);
    const float x = (float)area.x1 + 5.0f;
    const float y = (float)area.y1 + 5.0f;
    emp_check(emp_test_touch(1, true, x, y) == EMP_OK && emp_test_touch(1, false, x, y) == EMP_OK &&
                  emp_test_click(shown) == EMP_OK && press(LV_KEY_ENTER) && emp_test_text(" ") == EMP_OK &&
                  has_focus(shown),
              "the user uses the button in the visible panel");
    for (int i = 0; i < 4; i++) {
        emp_check(press(LV_KEY_NEXT) && press(LV_KEY_ENTER), "the user presses Tab and Enter");
    }
    emp_check(events == 0U, "a widget in a hidden panel gets no input");

    lv_group_focus_obj(shown);
    emp_check(emp_tabs_set_selected(tabs, 1) == EMP_OK, "the app selects a different panel");
    for (size_t i = 0; i < 3U; i++) {
        emp_check(lv_obj_add_event_cb(shown, count_event, codes[i], &events) != NULL, "the test counts the events");
    }
    events = 0;
    emp_check(press(LV_KEY_ENTER) && emp_test_text(" ") == EMP_OK && press(LV_KEY_DOWN) && events == 0U &&
                  !has_focus(shown) && !has_focus(hidden),
              "the button with the focus gets no more keys when the app hides its panel");
    emp_check(press(LV_KEY_NEXT) && has_focus(hidden), "Tab goes to the button in the new panel");
    lv_obj_delete(tabs);
}

/* The keyboard also scrolls the list and its parent. */
static void check_scroll(void)
{
    enum { MANY = 12 };
    static const emp_style_t box_style = {.w = 60, .h = 10};
    emp_tab_t items[MANY];
    for (size_t i = 0; i < MANY; i++) {
        items[i] = (emp_tab_t){.text = "Waypoint"};
    }
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, &box_style) == EMP_OK, "the box accepts the style");
    lv_obj_t *tabs =
        emp_tabs_create(box, &(emp_tabs_desc_t){.tabs = items, .tab_count = MANY, .accessible_name = "Many"});
    lv_obj_set_y(tabs, 200);
    lv_obj_t *button = add_button(emp_test_screen(), 180);
    lv_group_focus_obj(button);
    emp_check(emp_test_run(0) == EMP_OK && !lv_obj_is_visible(tab_at(tabs, 0)), "the tabs are below the edge of the box");
    emp_check(press(LV_KEY_NEXT) && lv_obj_is_visible(tab_at(tabs, 0)), "the box scrolls to the tabs with the focus");
    emp_check(press(LV_KEY_END) && lv_obj_is_visible(tab_at(tabs, MANY - 1)) && !lv_obj_is_visible(tab_at(tabs, 0)),
              "the list scrolls to the tab that the user selects");
    lv_obj_scroll_to_x(tab_list(tabs), 0, LV_ANIM_OFF);
    lv_group_focus_obj(button);
    emp_check(press(LV_KEY_NEXT) && lv_obj_is_visible(tab_at(tabs, MANY - 1)),
              "the list scrolls to the tab that gets the focus from the keyboard");

    /* A finger moves the list, but selects no tab. */
    const int32_t position = lv_obj_get_scroll_x(tab_list(tabs));
    emp_check(emp_test_touch(1, true, 100, 20) == EMP_OK && emp_test_run(20) == EMP_OK &&
                  emp_test_touch(1, true, 160, 20) == EMP_OK && emp_test_run(20) == EMP_OK &&
                  emp_test_touch(1, true, 220, 20) == EMP_OK && emp_test_run(20) == EMP_OK &&
                  emp_test_touch(1, false, 220, 20) == EMP_OK && emp_test_run(1000) == EMP_OK,
              "a finger moves to the right");
    emp_check(lv_obj_get_scroll_x(tab_list(tabs)) < position && emp_tabs_selected(tabs) == MANY - 1U,
              "a finger scrolls the list and selects no tab");
    lv_obj_clean(emp_test_screen());
}

/* --- What the callback can do --- */

typedef enum input {
    MOUSE,
    TOUCH,
    ARROW,
    SPACE,
    ENTER,
    INPUT_COUNT
} input_t;

static void delete_tabs(lv_obj_t *tabs, uint32_t index, void *user_data)
{
    count_change(tabs, index, user_data);
    lv_obj_delete(tabs);
}

static void delete_parent(lv_obj_t *tabs, uint32_t index, void *user_data)
{
    count_change(tabs, index, user_data);
    lv_obj_delete(lv_obj_get_parent(tabs));
}

static void delete_children(lv_obj_t *tabs, uint32_t index, void *user_data)
{
    count_change(tabs, index, user_data);
    lv_obj_clean(tabs);
}

static void close_window(lv_obj_t *tabs, uint32_t index, void *user_data)
{
    const app_t *app = user_data;
    count_change(tabs, index, user_data);
    emp_check(emp_window_close(app->window) == EMP_OK, "the callback closes the window");
}

static void refuse_change(lv_obj_t *tabs, uint32_t index, void *user_data)
{
    count_change(tabs, index, user_data);
    emp_check(emp_tabs_set_selected(tabs, 0) == EMP_OK, "the callback selects the old tab");
    lv_obj_set_state(tabs, LV_STATE_DISABLED, true);
}

static void fill_panel(lv_obj_t *tabs, uint32_t index, void *user_data)
{
    count_change(tabs, index, user_data);
    lv_obj_t *panel = emp_tabs_panel(tabs, index);
    lv_obj_clean(panel);
    (void)add_button(panel, 0);
}

/* The user selects the second tab. For Space and Enter, the first tab is disabled and selected. */
static void use_second_tab(input_t input, lv_obj_t *parent, change_t on_change, app_t *app)
{
    static const emp_tab_t second_only[] = {{.text = "One", .disabled = true}, {.text = "Two"}};
    const bool is_click_key = input == SPACE || input == ENTER;
    lv_obj_t *tabs = emp_tabs_create(parent, &(emp_tabs_desc_t){.tabs = is_click_key ? second_only : pair,
                                                               .tab_count = 2,
                                                               .on_change = on_change,
                                                               .accessible_name = "Pair",
                                                               .user_data = app});
    emp_check(tabs != NULL && emp_test_run(0) == EMP_OK, "the app creates tabs");
    app->changes = 0;
    lv_area_t area;
    lv_obj_get_coords(tab_at(tabs, 1), &area);
    lv_group_focus_obj(tab_list(tabs));
    emp_result_t result = EMP_OK;
    switch (input) {
    case MOUSE:
        result = emp_test_click(tab_at(tabs, 1));
        break;
    case TOUCH:
        result = emp_test_touch(1, true, (float)area.x1 + 5.0f, 10);
        result = result == EMP_OK ? emp_test_touch(1, false, (float)area.x1 + 5.0f, 10) : result;
        break;
    case ARROW:
        result = emp_test_key(LV_KEY_RIGHT, 0);
        break;
    case SPACE:
        result = emp_test_text(" ");
        break;
    default:
        result = emp_test_key(LV_KEY_ENTER, 0);
        break;
    }
    /* An arrow key closes the window at its press, and the testkit then cannot send the release. */
    const bool has_no_release = input == ARROW && on_change == close_window;
    emp_check((result == EMP_OK || has_no_release) && emp_test_run(20) == EMP_OK, "the app handles the input");
    emp_check(app->changes == 1U && app->index == 1U, "the callback runs one time");
}

static void check_callback(input_t input)
{
    app_t app = {0};
    lv_obj_t *screen = emp_test_screen();
    use_second_tab(input, screen, delete_tabs, &app);
    emp_check(lv_obj_get_child_count(screen) == 0U, "the callback can delete the component");

    static const emp_style_t box_style = {.w = 60, .h = 30};
    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, &box_style) == EMP_OK, "the box accepts the style");
    use_second_tab(input, box, delete_parent, &app);
    emp_check(lv_obj_get_child_count(screen) == 0U, "the callback can delete the parent");

    use_second_tab(input, screen, delete_children, &app);
    emp_check(lv_obj_get_child_count(app.changed) == 0U, "the callback can delete the children");
    lv_obj_delete(app.changed);

    use_second_tab(input, screen, refuse_change, &app);
    emp_check(emp_tabs_selected(app.changed) == 0U && lv_obj_has_state(app.changed, LV_STATE_DISABLED),
              "the callback can refuse the change and disable the component");
    lv_obj_delete(app.changed);

    use_second_tab(input, screen, fill_panel, &app);
    emp_check(press(LV_KEY_NEXT) && has_focus(lv_obj_get_child(emp_tabs_panel(app.changed, 1), 0)),
              "the callback can create a widget in the new panel, and Tab goes to it");
    lv_obj_delete(app.changed);

    emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 100}, &app.window) == EMP_OK &&
                  emp_test_select_window(app.window) == EMP_OK,
              "a second window opens");
    use_second_tab(input, emp_test_screen(), close_window, &app);
    emp_check(emp_window_screen(app.window) == NULL, "the callback can close the window");
    emp_check(emp_test_select_window(NULL) == EMP_OK, "the test uses the first window again");
}

/* --- Memory --- */

static void check_steady_frame(void)
{
    app_t app = {0};
    lv_obj_t *tabs = add_pair(emp_test_screen(), count_change, &app);
    lv_group_focus_obj(tab_list(tabs));
    emp_check(press(LV_KEY_RIGHT) && press(LV_KEY_LEFT) && emp_test_click(tab_at(tabs, 0)) == EMP_OK &&
                  emp_test_run(1000) == EMP_OK,
              "the first frames load the glyphs");
    const uint64_t before = emp_test_own_allocation_count();
    const uint32_t frames = emp_test_frame_count();
    for (int i = 0; i < 4; i++) {
        emp_check(emp_test_mouse_move(80, 10) == EMP_OK && emp_test_run(300) == EMP_OK &&
                      emp_test_click(tab_at(tabs, 0)) == EMP_OK && emp_test_run(300) == EMP_OK,
                  "the user moves the mouse and clicks the selected tab");
    }
    emp_check(emp_test_frame_count() > frames && emp_test_own_allocation_count() == before,
              "a frame with a new state allocates no memory");
    lv_obj_delete(tabs);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_pointer();
    check_arrows();
    check_disabled_selected();
    check_tab_key();
    check_hidden_panel();
    check_scroll();
    for (int input = 0; input < INPUT_COUNT; input++) {
        check_callback((input_t)input);
    }
    check_steady_frame();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
