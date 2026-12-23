/* The inspector does not change the inspected UI: its events, its focus, its hover state, its size and its layout. */

#include "inspector_view.h"

#include <emp_internal/input.h>
#include <empennage/devtools.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>

#include <stdio.h>
#include <string.h>

enum { WIDTH = 800, HEIGHT = 400 };

static const emp_style_t row = {.name = "row", .flow = EMP_ROW, .gap = 2, .pad = 4, .margin = 2, .w = EMP_FIT, .h = EMP_FIT};
static const emp_style_t item = {
    .name = "item", .w = 30, .h = 10, .border = 1, .shadow = EMP_SHADOW_MD, .bg = EMP_BLUE_500,
    .hover = {.bg = EMP_BLUE_600, .pad = 2}, .pressed = {.bg = EMP_BLUE_700},
};

typedef struct app {
    lv_obj_t *row;
    lv_obj_t *button;
    lv_obj_t *other;
    uint32_t events; /* without the events for the drawing */
    uint32_t clicks;
    uint32_t releases;
    uint32_t keys;
    lv_event_code_t last_event;
} app_t;

static app_t app;

/* The overlay is above the widgets, thus LVGL draws the widgets again. To draw a scrollbar, it asks for the size. */
static bool is_drawing(lv_event_code_t code)
{
    return code == LV_EVENT_COVER_CHECK || (code >= LV_EVENT_DRAW_MAIN_BEGIN && code <= LV_EVENT_DRAW_TASK_ADDED) ||
           code == LV_EVENT_GET_SELF_SIZE;
}

static void count_event(lv_event_t *event)
{
    const lv_event_code_t code = lv_event_get_code(event);
    if (is_drawing(code)) {
        return;
    }
    app.events++;
    app.last_event = code;
    app.clicks += code == LV_EVENT_CLICKED ? 1U : 0U;
    app.releases += code == LV_EVENT_RELEASED ? 1U : 0U;
    app.keys += code == LV_EVENT_KEY ? 1U : 0U;
}

static lv_group_t *focus_group(void)
{
    return emp_display_focus_group(lv_obj_get_display(emp_test_screen()));
}

static lv_obj_t *add_button(lv_obj_t *parent)
{
    lv_obj_t *button = lv_button_create(parent);
    emp_check(emp_style_apply(button, &item) == EMP_OK, "the button accepts the style");
    (void)lv_obj_add_event_cb(button, count_event, LV_EVENT_ALL, NULL);
    lv_group_add_obj(focus_group(), button);
    return button;
}

static void make_app(void)
{
    app = (app_t){0};
    emp_check(emp_test_mouse_move(WIDTH - 1, HEIGHT - 1) == EMP_OK, "the mouse is not over a button");
    app.row = lv_obj_create(emp_test_screen());
    emp_check(emp_style_apply(app.row, &row) == EMP_OK, "the row accepts the style");
    (void)lv_obj_add_event_cb(app.row, count_event, LV_EVENT_ALL, NULL);
    (void)lv_obj_add_event_cb(emp_test_screen(), count_event, LV_EVENT_ALL, NULL);
    app.button = add_button(app.row);
    app.other = add_button(app.row);
    emp_check(emp_test_run(500) == EMP_OK, "the app runs");
}

static void clean_app(void)
{
    (void)lv_obj_remove_event_cb(emp_test_screen(), count_event);
    lv_obj_clean(emp_test_screen());
}

static lv_point_t center_of(const lv_obj_t *widget)
{
    lv_area_t area;
    lv_obj_get_coords(widget, &area);
    return (lv_point_t){(area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2};
}

static void move_to(const lv_obj_t *widget)
{
    const lv_point_t point = center_of(widget);
    emp_check(emp_test_mouse_move((float)point.x, (float)point.y) == EMP_OK, "the mouse moves");
}

static void press_inspector_key(void)
{
    emp_check(emp_test_key(EMP_KEY_F12, 0) == EMP_OK && emp_test_run(20) == EMP_OK, "the user presses the key");
}

static bool is_open(void)
{
    return view_is_open(emp_test_screen());
}

/* --- Nothing changes --- */

/* All facts about the app that the inspector could change */
typedef struct snapshot {
    lv_area_t areas[3];
    lv_state_t states[3];
    uint32_t children;
    int32_t scroll_y;
    lv_obj_t *focused;
    uint32_t group_size;
    lv_obj_t *screen;
    lv_color_t color;
    int32_t pad;
} snapshot_t;

static snapshot_t take_snapshot(void)
{
    lv_obj_t *const widgets[] = {app.row, app.button, app.other};
    snapshot_t snapshot;
    (void)memset(&snapshot, 0, sizeof(snapshot)); /* memcmp also compares the bytes between the members. */
    for (size_t i = 0; i < 3U; i++) {
        lv_obj_get_coords(widgets[i], &snapshot.areas[i]);
        snapshot.states[i] = lv_obj_get_state(widgets[i]);
    }
    snapshot.children = lv_obj_get_child_count(emp_test_screen());
    snapshot.scroll_y = lv_obj_get_scroll_y(emp_test_screen());
    snapshot.focused = lv_group_get_focused(focus_group());
    snapshot.group_size = lv_group_get_obj_count(focus_group());
    snapshot.screen = lv_display_get_screen_active(lv_obj_get_display(emp_test_screen()));
    snapshot.color = lv_obj_get_style_bg_color(app.button, LV_PART_MAIN);
    snapshot.pad = lv_obj_get_style_pad_top(app.button, LV_PART_MAIN);
    return snapshot;
}

static void check_unchanged(const snapshot_t *before, uint32_t events, const char *description)
{
    const snapshot_t now = take_snapshot();
    emp_check(memcmp(&now, before, sizeof(now)) == 0, description);
    if (app.events != events) {
        (void)printf("The app got %u events. The last one is %s.\n", (unsigned int)(app.events - events),
                     lv_event_code_get_name(app.last_event));
    }
    emp_check(app.events == events, "the widgets of the app get no event");
}

static void check_nothing_changes(void)
{
    make_app();
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && emp_test_key(LV_KEY_NEXT, 0) == EMP_OK,
              "the keyboard moves the focus to the second button");
    move_to(app.button);
    emp_check(emp_test_run(500) == EMP_OK && lv_obj_has_state(app.button, LV_STATE_HOVERED) &&
                  lv_obj_has_state(app.other, LV_STATE_FOCUS_KEY),
              "one button has the hover state, and one button has the focus");
    const snapshot_t before = take_snapshot();
    const uint32_t events = app.events;
    const uint32_t callbacks = lv_obj_get_event_count(app.other);

    press_inspector_key();
    emp_check(is_open(), "the inspector opens");
    check_unchanged(&before, events, "the open inspector changes nothing");
    move_to(app.other);
    emp_check(emp_test_run(20) == EMP_OK, "the app runs");
    check_unchanged(&before, events, "the movement of the mouse does not change the hover state");
    emp_check(emp_test_mouse_button(true) == EMP_OK && emp_test_run(500) == EMP_OK, "the user holds the button");
    check_unchanged(&before, events, "a selection changes nothing");
    emp_check(view_has(emp_test_screen(), "States: focus"), "the panel has the states of the selected widget");
    emp_check(emp_test_mouse_button(false) == EMP_OK && emp_test_mouse_wheel(-3) == EMP_OK &&
                  emp_test_touch(1, true, 60, 60) == EMP_OK && emp_test_touch(1, true, 60, 90) == EMP_OK &&
                  emp_test_touch(1, false, 60, 90) == EMP_OK && emp_test_run(100) == EMP_OK,
              "the user releases the button, turns the wheel and uses a finger");
    check_unchanged(&before, events, "the wheel and a finger change nothing");
    move_to(app.button);
    emp_check(emp_test_run(20) == EMP_OK, "the mouse is at its first place");
    press_inspector_key();
    emp_check(!is_open(), "the inspector closes");
    check_unchanged(&before, events, "the closed inspector changed nothing");
    emp_check(lv_obj_get_event_count(app.other) == callbacks, "the inspector leaves no callback in a widget");
    clean_app();
}

/* The app must work as before after the inspector closed. */
static void check_after_close(void)
{
    make_app();
    move_to(app.button);
    press_inspector_key();
    move_to(app.other);
    emp_check(lv_obj_has_state(app.button, LV_STATE_HOVERED), "the hover state waits");
    press_inspector_key();
    emp_check(!lv_obj_has_state(app.button, LV_STATE_HOVERED) && lv_obj_has_state(app.other, LV_STATE_HOVERED),
              "the hover state follows the mouse after the inspector closed");
    emp_check(emp_test_click(app.button) == EMP_OK && app.clicks == 1U, "a click reaches the app");
    clean_app();
}

/* --- A press and its release have the same receiver --- */

static void check_presses(void)
{
    make_app();
    move_to(app.button);
    emp_check(emp_test_mouse_button(true) == EMP_OK && lv_obj_has_state(app.button, LV_STATE_PRESSED),
              "the user presses the button of the app");
    press_inspector_key();
    emp_check(is_open() && lv_obj_has_state(app.button, LV_STATE_PRESSED), "the button stays pressed");
    emp_check(emp_test_mouse_button(false) == EMP_OK && !lv_obj_has_state(app.button, LV_STATE_PRESSED) &&
                  app.clicks == 1U && app.releases == 1U,
              "the app gets the release of its press");
    emp_check(emp_test_run(0) == EMP_OK && view_has(emp_test_screen(), "Click a widget"),
              "the release selects nothing");
    emp_check(emp_test_mouse_button(true) == EMP_OK, "the next press is for the inspector");
    press_inspector_key();
    emp_check(!is_open() && emp_test_mouse_button(false) == EMP_OK && emp_test_run(20) == EMP_OK &&
                  app.clicks == 1U && app.releases == 1U,
              "the app does not get the release of a press in the inspector");

    const lv_point_t point = center_of(app.other);
    press_inspector_key();
    emp_check(emp_test_touch(7, true, (float)point.x, (float)point.y) == EMP_OK, "a finger touches the inspector");
    press_inspector_key();
    emp_check(!is_open() && emp_test_touch(7, true, (float)point.x + 1.0f, (float)point.y) == EMP_OK &&
                  emp_test_touch(7, false, (float)point.x + 1.0f, (float)point.y) == EMP_OK && app.clicks == 1U,
              "the app does not get the rest of this touch");
    emp_check(emp_test_touch(7, true, (float)point.x, (float)point.y) == EMP_OK &&
                  emp_test_touch(7, false, (float)point.x, (float)point.y) == EMP_OK && app.clicks == 2U,
              "the app gets the next touch");
    clean_app();
}

static void check_keys(void)
{
    make_app();
    emp_check(emp_inspector_start(LV_KEY_ENTER) == EMP_OK, "the app selects the Enter key");
    lv_group_focus_obj(app.button);
    app.keys = 0;
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && is_open(), "the key opens the inspector");
    emp_check(app.keys == 0U && app.clicks == 0U && app.releases == 0U && !lv_obj_has_state(app.button, LV_STATE_PRESSED),
              "the app gets no press and no release of the key");
    emp_check(emp_test_text("a") == EMP_OK && app.keys == 1U, "the app gets the other keys");
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && lv_group_get_focused(focus_group()) == app.other,
              "the keyboard still moves the focus");
    emp_check(emp_test_key(LV_KEY_ENTER, 0) == EMP_OK && !is_open(), "the key closes the inspector");

    const lv_state_t states = lv_obj_get_state(app.other);
    emp_check(emp_inspector_start(LV_KEY_NEXT) == EMP_OK && emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && is_open() &&
                  emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && !is_open(),
              "Tab opens and closes the inspector");
    emp_check(lv_group_get_focused(focus_group()) == app.other && lv_obj_get_state(app.other) == states &&
                  emp_inspector_start(0) == EMP_OK,
              "a key of the inspector does not move the focus");
    clean_app();
}

/* The testkit cannot hold this key, thus the test sends the events of the system itself. */
static void check_held_key(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(NULL, &window) == EMP_OK, "a window opens");
    emp_input_t key = {.kind = EMP_INPUT_KEY, .key = EMP_KEY_F12, .pressed = true};
    emp_check(emp_window_input(window, &key) == EMP_OK, "the user presses the key");
    key.repeated = true;
    emp_check(emp_window_input(window, &key) == EMP_OK && view_is_open(emp_window_screen(window)),
              "a held key does not close the inspector again");
    emp_check(emp_window_close(window) == EMP_OK, "the window closes");
}

/* --- Frames --- */

static void check_frames(void)
{
    make_app();
    press_inspector_key();
    move_to(app.button);
    emp_check(emp_test_mouse_button(true) == EMP_OK && emp_test_mouse_button(false) == EMP_OK &&
                  emp_test_run(100) == EMP_OK,
              "the user selects a button");
    const uint32_t frames = emp_test_frame_count();
    const uint64_t allocations = emp_test_allocation_count();
    emp_check(emp_test_run(1000) == EMP_OK && emp_test_frame_count() == frames &&
                  emp_test_allocation_count() == allocations,
              "an idle app with an open inspector draws and allocates nothing");
    const uint64_t own_allocations = emp_test_own_allocation_count();
    for (int32_t i = 0; i < 5; i++) {
        lv_obj_set_style_opa(app.other, (lv_opa_t)(200 + i), LV_PART_MAIN);
        emp_check(emp_test_run(20) == EMP_OK, "the app draws a change");
    }
    emp_check(emp_test_frame_count() > frames && emp_test_own_allocation_count() == own_allocations,
              "a frame that draws allocates nothing in Empennage");
    press_inspector_key();
    clean_app();
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    emp_check(emp_inspector_start(0) == EMP_OK, "the inspector starts");
    check_nothing_changes();
    check_after_close();
    check_presses();
    check_keys();
    check_held_key();
    check_frames();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
