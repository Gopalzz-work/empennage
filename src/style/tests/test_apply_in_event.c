/* An app changes the styles of a widget in an event of this widget, and can delete the widget in the same event. LVGL 9.6.1
 * then reads released memory if the widget got a new callback in the event. The address sanitizer finds this. */

#include <emp_internal/memory.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>

#include <stddef.h>

static const emp_style_t box = {.pad = 2, .w = 40, .bg = EMP_BLUE_500, .pressed = {.pad = 6}};
static const emp_style_t other_box = {.pad = 3, .bg = EMP_RED_500};
static const emp_style_t knob = {.bg = EMP_RED_500};
static const emp_style_t grid = {.flow = EMP_GRID, .cols = 2, .w = 40, .gap = 1};
static const emp_style_t glass = {.backdrop_blur = EMP_BLUR_SM, .radius = EMP_RADIUS_LG};

typedef enum change {
    FIRST_STYLE,
    SECOND_PART,
    NEW_GRID,
    NEW_BACKDROP,
    ALL_CHANGES,
    REMOVE_NEW,     /* The app applies the first style and removes it in the same event. */
    REPLACE_OLD,    /* The app removes the only style and applies a different one in the same event. */
    DELETE_ANIMATIONS,
    CHANGE_COUNT
} change_t;

static const char *const change_names[CHANGE_COUNT] = {
    "the first style", "a second part", "a grid", "a backdrop blur", "all changes",
    "a style for a moment", "a different style", "a style without animations",
};

typedef struct app {
    change_t change;
    bool deletes;
    unsigned int calls;
} app_t;

static void apply(lv_obj_t *widget, const emp_style_t *style)
{
    emp_check(emp_style_apply(widget, style) == EMP_OK, "the widget accepts the style in its event");
}

static void change_styles(lv_obj_t *widget, change_t change)
{
    if (change == REPLACE_OLD) {
        emp_check(emp_style_remove(widget, &box) == EMP_OK, "the widget loses its only style");
        apply(widget, &other_box);
        return;
    }
    apply(widget, &box);
    if (change == SECOND_PART || change == ALL_CHANGES) {
        emp_check(emp_style_apply_part(widget, LV_PART_KNOB, &knob) == EMP_OK, "the part accepts the style");
    }
    if (change == NEW_GRID || change == ALL_CHANGES) {
        apply(widget, &grid);
    }
    if (change == NEW_BACKDROP || change == ALL_CHANGES) {
        apply(widget, &glass);
    }
    if (change == REMOVE_NEW) {
        emp_check(emp_style_remove(widget, &box) == EMP_OK, "the widget loses its new style");
    }
    if (change == DELETE_ANIMATIONS) {
        (void)lv_anim_delete(widget, NULL);
    }
}

static void handle_event(lv_event_t *event)
{
    app_t *app = lv_event_get_user_data(event);
    lv_obj_t *widget = lv_event_get_current_target_obj(event);
    app->calls++;
    change_styles(widget, app->change);
    if (app->deletes) {
        lv_obj_delete(widget);
    }
}

/* The widget has one callback of the app, thus the list of its callbacks is full. */
static lv_obj_t *add_widget(app_t *app)
{
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    emp_check(lv_obj_add_event_cb(widget, handle_event, LV_EVENT_REFRESH, app) != NULL, "the app has a callback");
    if (app->change != FIRST_STYLE && app->change != ALL_CHANGES && app->change != REMOVE_NEW &&
        app->change != DELETE_ANIMATIONS) {
        apply(widget, &box);
    }
    for (int i = 0; i < 4; i++) {
        lv_obj_set_size(lv_obj_create(widget), 20, 20);
    }
    return widget;
}

static bool has_cells(lv_obj_t *widget)
{
    const lv_obj_t *first = lv_obj_get_child(widget, 0);
    const lv_obj_t *second = lv_obj_get_child(widget, 1);
    const lv_obj_t *third = lv_obj_get_child(widget, 2);
    return lv_obj_get_x(second) > lv_obj_get_x(first) && lv_obj_get_y(second) == lv_obj_get_y(first) &&
           lv_obj_get_x(third) == lv_obj_get_x(first) && lv_obj_get_y(third) > lv_obj_get_y(first);
}

/* All callbacks of Empennage work after the event. */
static void check_widget(lv_obj_t *widget, change_t change)
{
    const char *name = change_names[change];
    if (change == NEW_GRID || change == ALL_CHANGES) {
        emp_check(has_cells(widget), name);
    }
    if (change == NEW_BACKDROP || change == ALL_CHANGES) {
        emp_check(lv_obj_is_send_draw_task_events(widget), name);
    }
    if (change == REMOVE_NEW) {
        emp_check(lv_obj_get_style_width(widget, LV_PART_MAIN) != 160, name);
        return;
    }
    emp_check(lv_obj_get_style_pad_top(widget, LV_PART_MAIN) == (change == REPLACE_OLD ? 12 : 8), name);
    lv_obj_add_state(widget, LV_STATE_PRESSED);
    lv_obj_update_layout(widget);
    const lv_obj_t *child = lv_obj_get_child(widget, 0);
    lv_area_t outer;
    lv_area_t inner;
    lv_obj_get_coords(widget, &outer);
    lv_obj_get_coords(child, &inner);
    emp_check(inner.y1 - outer.y1 == lv_obj_get_style_space_top(widget, LV_PART_MAIN), "a new state changes the layout");
    emp_check(emp_test_run(20) == EMP_OK, "the app draws the new state");
}

static void check_change(change_t change, bool deletes)
{
    app_t app = {.change = change, .deletes = deletes};
    lv_obj_t *widget = add_widget(&app);
    emp_check(emp_test_run(20) == EMP_OK, "the app draws the widget");
    const lv_result_t result = lv_obj_send_event(widget, LV_EVENT_REFRESH, NULL);
    emp_check(app.calls == 1U && (result == LV_RESULT_INVALID) == deletes, change_names[change]);
    if (!deletes) {
        emp_check(emp_test_run(20) == EMP_OK, "the app draws the new style");
        check_widget(widget, change);
        lv_obj_delete(widget);
    }
    emp_check(emp_test_run(20) == EMP_OK && lv_obj_get_child_count(emp_test_screen()) == 0U, "the widget is deleted");
}

/* The app deletes the widget after the event, but before the next frame. */
static void check_delete_after_event(void)
{
    app_t app = {.change = ALL_CHANGES};
    lv_obj_t *widget = add_widget(&app);
    emp_check(lv_obj_send_event(widget, LV_EVENT_REFRESH, NULL) == LV_RESULT_OK, "the event ends");
    lv_obj_delete(widget);
    emp_check(emp_test_run(20) == EMP_OK, "the app draws without the widget");
}

static bool fails(size_t size)
{
    (void)size;
    return true;
}

/* There is no memory after the event. The styles still work later, and the app can delete the widget earlier. */
static void check_no_memory(bool deletes)
{
    app_t app = {.change = ALL_CHANGES};
    lv_obj_t *widget = add_widget(&app);
    emp_check(lv_obj_send_event(widget, LV_EVENT_REFRESH, NULL) == LV_RESULT_OK, "the event ends");
    emp_memory_simulate_failure(fails);
    (void)lv_timer_handler(); /* A frame of LVGL needs memory, thus the test runs only the timers. */
    if (deletes) {
        lv_obj_delete(widget);
    }
    emp_memory_simulate_failure(NULL);
    emp_check(emp_test_run(500) == EMP_OK, "the app has memory again");
    if (!deletes) {
        check_widget(widget, ALL_CHANGES);
        lv_obj_delete(widget);
    }
}

static void check_stop(void)
{
    app_t app = {.change = ALL_CHANGES};
    lv_obj_t *widget = add_widget(&app);
    emp_check(lv_obj_send_event(widget, LV_EVENT_REFRESH, NULL) == LV_RESULT_OK, "the event ends");
    emp_check(emp_test_stop() == EMP_OK, "the app stops before the next frame");
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    for (int change = 0; change < CHANGE_COUNT; change++) {
        check_change((change_t)change, false);
        if (change != DELETE_ANIMATIONS) { /* emp_style_callback.c describes this limit. */
            check_change((change_t)change, true);
        }
    }
    check_delete_after_event();
    check_no_memory(false);
    check_no_memory(true);
    check_stop();
    return emp_check_exit_code();
}
