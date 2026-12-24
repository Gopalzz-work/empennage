/* An app that runs for a long time does not use more and more memory. The test draws many frames, and it compares the
 * memory after each round of equal frames. */

#include "used_memory.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum {
    WIDTH = 480,
    HEIGHT = 400,
    BUTTONS = 24,
    FRAME_TIME = 16,         /* milliseconds */
    ROUND_FRAMES = 60,
    WARM_UP_ROUNDS = 3,      /* The caches then contain all glyphs and styles. */
    ROUNDS = 25,
    SCROLL_STEP = 37         /* display pixels. A step thus also shows a part of a row. */
};

typedef struct app {
    lv_obj_t *page;
    lv_obj_t *table_body;
    lv_obj_t *buttons[BUTTONS];
} app_t;

/* --- Widgets --- */

static void write_cell(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data)
{
    (void)table;
    (void)user_data;
    (void)snprintf(text, size, "%c%u", column == 0U ? 'W' : 'F', (unsigned int)(row * 137U));
}

static void open_app(app_t *app)
{
    static const emp_style_t page = {.flow = EMP_ROW_WRAP, .gap = 3, .pad = 4, .w = EMP_FULL, .h = EMP_FULL,
                                     .bg = EMP_BACKGROUND};
    static const emp_style_t table_style = {.w = EMP_FULL, .h = 40};
    static const emp_table_column_t columns[] = {{.title = "Waypoint"}, {.title = "Altitude"}};
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    app->page = lv_obj_create(emp_test_screen());
    emp_check(emp_style_apply(app->page, &page) == EMP_OK, "the page accepts the style");
    lv_obj_t *table = emp_table_create(app->page, &(emp_table_desc_t){
                                                      .columns = columns, .column_count = 2, .row_count = 10000,
                                                      .get_cell = write_cell, .style = &table_style,
                                                      .accessible_name = "Waypoints"});
    emp_check(table != NULL && lv_obj_get_child_count(table) == 2U, "the app creates a table");
    app->table_body = lv_obj_get_child(table, 1);
    for (size_t i = 0; i < BUTTONS; i++) {
        app->buttons[i] = emp_button_create(app->page, &(emp_button_desc_t){.text = "Button",
                                                                            .variant = (emp_button_variant_t)(i % 3U)});
        emp_check(app->buttons[i] != NULL, "the app creates a button");
    }
}

/* --- The change of each frame. A round starts and ends with the same UI. --- */

static void draw_again(app_t *app, int frame)
{
    (void)frame;
    (void)lv_obj_invalidate(app->page);
}

static int32_t there_and_back(int frame)
{
    return SCROLL_STEP * (frame < ROUND_FRAMES / 2 ? frame + 1 : ROUND_FRAMES - frame - 1);
}

static void scroll(app_t *app, int frame)
{
    lv_obj_scroll_to_y(app->page, there_and_back(frame), LV_ANIM_OFF);
    lv_obj_scroll_to_y(app->table_body, there_and_back(frame), LV_ANIM_OFF);
}

/* The transitions of several buttons run at the same time. */
static void change_states(app_t *app, int frame)
{
    static const lv_state_t states[] = {LV_STATE_HOVERED, LV_STATE_PRESSED, LV_STATE_FOCUS_KEY, LV_STATE_DISABLED};
    lv_obj_t *button = app->buttons[frame / 2 % BUTTONS];
    lv_obj_set_state(button, states[frame / 2 % 4], frame % 2 == 0);
}

typedef struct activity {
    const char *name;
    void (*change)(app_t *app, int frame);
} activity_t;

static void run_round(app_t *app, const activity_t *activity)
{
    bool drawn = true;
    for (int frame = 0; frame < ROUND_FRAMES; frame++) {
        activity->change(app, frame);
        drawn = emp_test_run(FRAME_TIME) == EMP_OK && drawn;
    }
    emp_check(drawn && emp_test_run(1000) == EMP_OK, activity->name); /* All transitions end. */
}

int main(void)
{
    static const activity_t activities[] = {
        {"a steady UI", draw_again}, {"a UI that scrolls", scroll}, {"a UI that changes its states", change_states}};
    app_t app;
    open_app(&app);
    for (size_t i = 0; i < sizeof(activities) / sizeof(activities[0]); i++) {
        for (int round = 0; round < WARM_UP_ROUNDS; round++) {
            run_round(&app, &activities[i]);
        }
        const size_t memory = used_memory();
        for (int round = 0; round < ROUNDS; round++) {
            run_round(&app, &activities[i]);
        }
        const size_t end = used_memory();
        (void)printf("%s: %zu bytes, then %zu bytes\n", activities[i].name, memory, end);
        emp_check(end <= memory, "the memory does not grow while the app draws");
    }
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
