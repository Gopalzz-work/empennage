/* The mouse, a finger and the keyboard in a table, and callbacks that delete or change it. */

#include "table_app.h"

#include <empennage/testkit.h>
#include <string.h>

/* The body has 278 pixels: 7 full rows and a part of the next one. */
static const emp_style_t test_style = {.name = "test table", .h = 80};
enum { PAGE = 7 };

static lv_obj_t *add_table(table_app_t *app, uint32_t row_count)
{
    return table_app_add(emp_test_screen(), app, row_count, &test_style, table_app_select);
}

/* --- Mouse and touch --- */

static void check_mouse(void)
{
    table_app_t app = {0};
    lv_obj_t *table = add_table(&app, 1000);
    emp_check(table_app_click(table, 3) == EMP_OK && app.selects == 1U && app.selected == 3U &&
                  emp_table_selected(table) == 3U,
              "a click selects a row");
    emp_check(lv_obj_has_state(table, LV_STATE_FOCUSED) && !lv_obj_has_state(table, LV_STATE_FOCUS_KEY),
              "a click on a row gives the focus to the table, without a ring");
    emp_check(table_app_click(table, 3) == EMP_OK && app.selects == 1U, "a click on the selected row calls nothing");

    /* The wheel moves the rows by 100 pixels. Row 2 then has 8 pixels below the header. */
    emp_check(emp_test_mouse_wheel(-1) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  lv_obj_get_scroll_y(table_app_body(table)) == 100,
              "the wheel scrolls the table");
    emp_check(emp_test_mouse_move(20, TABLE_ROWS_TOP - 10) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK && app.selects == 1U,
              "a row behind the header does not react");
    for (uint32_t i = 0; i < lv_obj_get_child_count(table_app_body(table)); i++) {
        emp_check(!lv_obj_has_state(lv_obj_get_child(table_app_body(table), (int32_t)i), LV_STATE_HOVERED),
                  "a row behind the header has no hover state");
    }
    emp_check(emp_test_mouse_move(20, TABLE_ROWS_TOP + 4) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK && app.selected == 2U,
              "the visible part of the same row reacts");
    emp_check(emp_test_mouse_wheel(-1000) == EMP_OK && emp_test_run(0) == EMP_OK && table_app_shows(table, 999) &&
                  lv_obj_get_scroll_bottom(table_app_body(table)) == 0 && table_app_click(table, 999) == EMP_OK &&
                  app.selected == 999U,
              "the wheel can go to the last row");
    lv_obj_delete(table);
}

/* The user holds the button of the mouse, and the rows move. */
static void check_scroll_during_press(void)
{
    table_app_t app = {0};
    lv_obj_t *table = add_table(&app, 1000);
    emp_check(emp_test_mouse_move(20, TABLE_ROWS_TOP + 10) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_table_set_selected(table, 500) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK && app.selects == 0U && emp_table_selected(table) == 500U,
              "a widget that gets a different row between the press and the release selects nothing");
    emp_check(table_app_click(table, 499) == EMP_OK && app.selected == 499U, "the next click works");
    lv_obj_delete(table);
}

static void check_hover(void)
{
    table_app_t app = {0};
    lv_obj_t *table = add_table(&app, 1000);
    const lv_obj_t *row = lv_obj_get_child(table_app_body(table), 0);
    emp_check(emp_test_mouse_move(20, TABLE_ROWS_TOP + 10) == EMP_OK && lv_obj_has_state(row, LV_STATE_HOVERED),
              "the row below the mouse has the hover state");
    emp_check(emp_test_mouse_wheel(-20) == EMP_OK && emp_test_run(0) == EMP_OK && !lv_obj_has_state(row, LV_STATE_HOVERED),
              "the hover state does not move to a different row");
    lv_obj_delete(table);
}

static void check_touch(void)
{
    table_app_t app = {0};
    lv_obj_t *table = add_table(&app, 1000);
    emp_check(emp_test_touch(1, true, 20, TABLE_ROWS_TOP + 40) == EMP_OK &&
                  emp_test_touch(1, false, 20, TABLE_ROWS_TOP + 40) == EMP_OK && app.selects == 1U && app.selected == 1U,
              "a finger selects a row");
    emp_check(emp_test_touch(1, true, 20, 300) == EMP_OK, "a finger touches a row");
    for (int i = 1; i <= 20; i++) {
        emp_check(emp_test_touch(1, true, 20, (float)(300 - 10 * i)) == EMP_OK && emp_test_run(10) == EMP_OK,
                  "the finger moves");
    }
    emp_check(emp_test_touch(1, false, 20, 100) == EMP_OK && emp_test_run(2000) == EMP_OK &&
                  lv_obj_get_scroll_y(table_app_body(table)) >= 180 && app.selects == 1U,
              "a finger scrolls the table and selects no row");
    lv_obj_delete(table);
}

static void check_disabled(void)
{
    table_app_t app = {0};
    lv_obj_t *table = add_table(&app, 1000);
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK, "the user presses Tab");
    lv_obj_set_state(table, LV_STATE_DISABLED, true);
    emp_check(table_app_click(table, 1) == EMP_OK && emp_test_key(LV_KEY_DOWN, 0) == EMP_OK && app.selects == 0U,
              "a disabled table does not react");
    emp_check(emp_test_resize(640, 900) == EMP_OK, "the window is larger");
    static const emp_style_t high = {.h = 160};
    emp_check(emp_style_apply(table, &high) == EMP_OK && emp_test_run(0) == EMP_OK && table_app_click(table, 12) == EMP_OK &&
                  app.selects == 0U,
              "the new rows of a disabled table do not react");
    lv_obj_set_state(table, LV_STATE_DISABLED, false);
    emp_check(table_app_click(table, 12) == EMP_OK && app.selected == 12U, "the app can enable the table again");
    emp_check(emp_test_resize(640, 480) == EMP_OK, "the window has its old size");
    lv_obj_delete(table);
}

/* --- Keyboard --- */

typedef struct step {
    uint32_t key;
    uint32_t selected;
    const char *description;
} step_t;

static void check_keys(void)
{
    static const step_t steps[] = {
        {LV_KEY_DOWN, 0, "without a selection, Down selects the first visible row"},
        {LV_KEY_UP, 0, "Up stops at the first row"},
        {LV_KEY_DOWN, 1, "Down selects the next row"},
        {EMP_KEY_PAGE_DOWN, 1 + PAGE, "Page Down moves by the number of full rows"},
        {EMP_KEY_PAGE_DOWN, 1 + 2 * PAGE, "Page Down moves again"},
        {EMP_KEY_PAGE_UP, 1 + PAGE, "Page Up moves back"},
        {LV_KEY_UP, PAGE, "Up selects the row above"},
        {LV_KEY_END, 99999, "End selects the last row"},
        {LV_KEY_DOWN, 99999, "Down stops at the last row"},
        {EMP_KEY_PAGE_DOWN, 99999, "Page Down stops at the last row"},
        {EMP_KEY_PAGE_UP, 99999 - PAGE, "Page Up moves from the last row"},
        {LV_KEY_LEFT, 99999 - PAGE, "Left has no effect"},
        {LV_KEY_ENTER, 99999 - PAGE, "Enter has no effect"},
        {LV_KEY_HOME, 0, "Home selects the first row"},
        {EMP_KEY_PAGE_UP, 0, "Page Up stops at the first row"},
    };
    table_app_t app = {0};
    lv_obj_t *table = add_table(&app, 100000);
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && lv_obj_has_state(table, LV_STATE_FOCUSED),
              "Tab gives the focus to the table");
    uint32_t selected = EMP_NO_INDEX;
    for (size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
        app.selects = 0;
        emp_check(emp_test_key(steps[i].key, 0) == EMP_OK && emp_test_run(0) == EMP_OK &&
                      emp_table_selected(table) == steps[i].selected && table_app_shows(table, steps[i].selected),
                  steps[i].description);
        const uint32_t expected = steps[i].selected != selected ? 1U : 0U;
        emp_check(app.selects == expected && (expected == 0U || app.selected == steps[i].selected),
                  "the table calls the app one time for each new selection");
        selected = steps[i].selected;
    }
    app.selects = 0;
    emp_check(emp_test_text("a") == EMP_OK && app.selects == 0U && emp_table_selected(table) == 0U,
              "a character has no effect");
    emp_check(emp_table_set_selected(table, 500) == EMP_OK && emp_table_set_selected(table, EMP_NO_INDEX) == EMP_OK &&
                  emp_test_key(LV_KEY_DOWN, 0) == EMP_OK && table_app_shows(table, 500) && app.selected == 500U - PAGE + 1U,
              "without a selection, a key does not leave the visible rows");
    lv_obj_delete(table);
}

/* The table is one stop for Tab, and Tab scrolls the parent until the table is visible. */
static void check_tab(void)
{
    table_app_t app = {0};
    lv_obj_t *before = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Before"});
    lv_obj_t *table = add_table(&app, 1000);
    lv_obj_t *after = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "After"});
    lv_obj_set_pos(before, 0, 340);
    lv_obj_set_pos(after, 100, 340);
    emp_check(emp_test_click(before) == EMP_OK && emp_test_key(LV_KEY_NEXT, 0) == EMP_OK &&
                  lv_obj_has_state(table, LV_STATE_FOCUSED) && emp_test_key(LV_KEY_DOWN, 0) == EMP_OK &&
                  app.selects == 1U && emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && lv_obj_has_state(after, LV_STATE_FOCUSED) &&
                  emp_test_key(LV_KEY_NEXT, EMP_MODIFIER_SHIFT) == EMP_OK && lv_obj_has_state(table, LV_STATE_FOCUSED),
              "the table is one stop for Tab");
    lv_obj_clean(emp_test_screen());
}

/* --- What the callback can do --- */

typedef enum input {
    MOUSE,
    TOUCH,
    KEY,
    INPUT_COUNT
} input_t;

/* The table is at the left top corner of the window. */
static void select_with(input_t input)
{
    emp_result_t result = EMP_OK;
    if (input == MOUSE) {
        result = emp_test_mouse_move(20, TABLE_ROWS_TOP + 10);
        result = result == EMP_OK ? emp_test_mouse_button(true) : result;
        result = result == EMP_OK ? emp_test_mouse_button(false) : result;
    } else if (input == TOUCH) {
        result = emp_test_touch(1, true, 20, TABLE_ROWS_TOP + 10);
        result = result == EMP_OK ? emp_test_touch(1, false, 20, TABLE_ROWS_TOP + 10) : result;
    } else {
        result = emp_test_key(LV_KEY_NEXT, 0);
        (void)emp_test_key(LV_KEY_DOWN, 0); /* An error if the press closed the window before the release. */
    }
    emp_check(result == EMP_OK && emp_test_run(20) == EMP_OK, "the app handles the input");
}

static void delete_table(lv_obj_t *table, uint32_t row, void *user_data)
{
    table_app_select(table, row, user_data);
    lv_obj_delete(table);
}

static void delete_parent(lv_obj_t *table, uint32_t row, void *user_data)
{
    table_app_select(table, row, user_data);
    lv_obj_delete(lv_obj_get_parent(table));
}

static void close_window(lv_obj_t *table, uint32_t row, void *user_data)
{
    const table_app_t *app = user_data;
    table_app_select(table, row, user_data);
    emp_check(emp_window_close(app->window) == EMP_OK, "the callback closes the window");
}

static void remove_rows(lv_obj_t *table, uint32_t row, void *user_data)
{
    table_app_select(table, row, user_data);
    emp_check(emp_table_update(table, 0) == EMP_OK, "the callback removes all rows");
}

static void change_rows(lv_obj_t *table, uint32_t row, void *user_data)
{
    table_app_select(table, row, user_data);
    emp_check(emp_table_update(table, 5000) == EMP_OK && emp_table_set_selected(table, 4000) == EMP_OK,
              "the callback changes the rows and the selection");
}

static void check_delete(input_t input)
{
    table_app_t app = {0};
    (void)table_app_add(emp_test_screen(), &app, 1000, &test_style, delete_table);
    select_with(input);
    emp_check(app.selects == 1U && lv_obj_get_child_count(emp_test_screen()) == 0U, "the callback can delete the table");

    static const emp_style_t box_style = {.w = EMP_FULL, .h = EMP_FULL};
    app.selects = 0;
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, &box_style) == EMP_OK, "the box accepts the style");
    (void)table_app_add(box, &app, 1000, &test_style, delete_parent);
    select_with(input);
    emp_check(app.selects == 1U && lv_obj_get_child_count(emp_test_screen()) == 0U,
              "the callback can delete the parent of the table");

    app.selects = 0;
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 400, .height = 340}, &app.window) == EMP_OK &&
                  emp_test_select_window(app.window) == EMP_OK,
              "a second window opens");
    (void)table_app_add(emp_test_screen(), &app, 1000, &test_style, close_window);
    select_with(input);
    emp_check(app.selects == 1U && emp_window_screen(app.window) == NULL, "the callback can close the window");
    emp_check(emp_test_select_window(NULL) == EMP_OK, "the test uses the first window again");
}

static void check_change(input_t input)
{
    table_app_t app = {0};
    lv_obj_t *table = table_app_add(emp_test_screen(), &app, 1000, &test_style, remove_rows);
    select_with(input);
    emp_check(app.selects == 1U && emp_table_selected(table) == EMP_NO_INDEX, "the callback can remove all rows");
    lv_obj_delete(table);

    app.selects = 0;
    table = table_app_add(emp_test_screen(), &app, 1000, &test_style, change_rows);
    select_with(input);
    emp_check(app.selects == 1U && emp_table_selected(table) == 4000U && table_app_shows(table, 4000),
              "the callback can add rows and select a different row");
    lv_obj_delete(table);
}

static void delete_target(lv_event_t *event)
{
    lv_obj_delete(lv_event_get_current_target_obj(event));
}

/* The app has its own callback for the focus. A press on a row gives the focus to the table. */
static void check_delete_on_focus(void)
{
    table_app_t app = {0};
    (void)emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "First", .style = &(emp_style_t){.top = 90}});
    lv_obj_t *table = add_table(&app, 1000);
    emp_check(lv_obj_add_event_cb(table, delete_target, LV_EVENT_FOCUSED, NULL) != NULL, "the app adds a callback");
    select_with(MOUSE);
    emp_check(app.selects == 0U && lv_obj_get_child_count(emp_test_screen()) == 1U,
              "a callback for the focus can delete the table");
    lv_obj_clean(emp_test_screen());
}

/* --- Memory --- */

static uint64_t allocations_of_frame(void)
{
    const uint64_t before = emp_test_allocation_count();
    emp_check(emp_test_run(0) == EMP_OK, "the app draws a frame");
    return emp_test_allocation_count() - before;
}

static void check_steady_scroll(void)
{
    table_app_t app = {0};
    lv_obj_t *table = add_table(&app, 100000);
    lv_obj_t *body = table_app_body(table);
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && emp_test_mouse_move(20, 100) == EMP_OK, "the user uses the table");
    /* The first frames load the glyphs. The numbers of these rows have all digits. */
    emp_check(emp_table_set_selected(table, 67890) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  emp_table_set_selected(table, 12345) == EMP_OK && emp_test_run(0) == EMP_OK,
              "the table shows all characters");
    const uint64_t own = emp_test_own_allocation_count();
    app.reads = 0;
    for (int i = 0; i < 50; i++) {
        emp_check(emp_test_mouse_wheel(i % 3 == 0 ? -7.0f : 1.0f) == EMP_OK && emp_test_run(10) == EMP_OK &&
                      emp_test_key(i % 2 == 0 ? (uint32_t)EMP_KEY_PAGE_DOWN : (uint32_t)LV_KEY_UP, 0) == EMP_OK &&
                      emp_test_run(10) == EMP_OK,
                  "the user scrolls");
    }
    emp_check(app.reads > 500U && emp_test_own_allocation_count() == own, "Empennage allocates nothing during a scroll");

    /* Both frames draw the same rows. The first one also gives new content to all row widgets. */
    emp_check(emp_table_set_selected(table, EMP_NO_INDEX) == EMP_OK && emp_test_run(1000) == EMP_OK, "the table is idle");
    for (int i = 0; i < 10; i++) {
        app.reads = 0;
        const uint64_t before = emp_test_allocation_count();
        lv_obj_scroll_to_y(body, 36 * 1000 * (i + 1), LV_ANIM_OFF);
        emp_check(emp_test_run(0) == EMP_OK, "the app draws the scrolled rows");
        const uint64_t scroll = emp_test_allocation_count() - before;
        (void)lv_obj_invalidate(body);
        const uint64_t redraw = allocations_of_frame();
        emp_check(app.reads >= 14U && redraw > 0U && scroll <= redraw,
                  "a frame after a scroll allocates only the draw tasks of LVGL");
    }
    emp_check(allocations_of_frame() == 0U, "an idle frame allocates nothing");
    lv_obj_delete(table);
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 640, .height = 480}) == EMP_OK, "the test app starts");
    check_mouse();
    check_scroll_during_press();
    check_hover();
    check_touch();
    check_disabled();
    check_keys();
    check_tab();
    for (int input = 0; input < INPUT_COUNT; input++) {
        check_delete((input_t)input);
        check_change((input_t)input);
    }
    check_delete_on_focus();
    check_steady_scroll();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
