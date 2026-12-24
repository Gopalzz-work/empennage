/* Vulkan windows open, close and change their size and scale in a random order, also in callbacks. The seed is fixed, thus each
 * run has the same order. Each message of the validation layers is a failed check. All windows share one GPU device and one
 * glyph texture. */

#include "real_window.h"
#include "vulkan_window.h"

#include <emp_internal/input.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

enum {
    STEPS = 160,
    STEPS_PER_LOOK = 20,
    COLUMNS = 4,
    CELL_SIZE = 235, /* The windows and their title bars do not cover each other. An X server without a compositor would lose
                      * the images. */
    SIZE_MIN = 170   /* logical pixels, with space for the boxes */
};

typedef struct item {
    test_window_t view; /* view.window is NULL if the window is closed. */
    int number;
} item_t;

static item_t items[EMP_WINDOWS_MAX];
static vulkan_spy_t *spy;

/* Returns a number from 0 to limit - 1 (xorshift). */
static int random_number(int limit)
{
    static uint32_t state = 30;
    state ^= state << 13U;
    state ^= state >> 17U;
    state ^= state << 5U;
    return (int)(state % (uint32_t)limit);
}

static item_t *random_item(void)
{
    return &items[random_number(EMP_WINDOWS_MAX)];
}

static unsigned int count_open(void)
{
    unsigned int count = 0;
    for (int i = 0; i < EMP_WINDOWS_MAX; i++) {
        count += items[i].view.window != NULL ? 1U : 0U;
    }
    return count;
}

/* --- Actions --- */

static void change_size(const item_t *item)
{
    emp_check(emp_window_set_size(item->view.window, SIZE_MIN + random_number(16), SIZE_MIN + random_number(16)) == EMP_OK,
              "a window changes its size");
}

static void open_item(item_t *item)
{
    static const emp_style_t style = {.font = EMP_FONT_SANS, .text_size = EMP_TEXT_BASE, .text_color = EMP_WHITE};
    char title[32] = "";
    (void)SDL_snprintf(title, sizeof(title), "Empennage order %d", item->number);
    emp_test_open_window(&item->view, title, (emp_present_mode_t)random_number(3));
    if (item->view.window == NULL) {
        return;
    }
    emp_check(SDL_SetWindowPosition(item->view.system_window, 20 + item->number % COLUMNS * CELL_SIZE,
                                    40 + item->number / COLUMNS * CELL_SIZE),
              "the window gets its place");
    change_size(item);
    lv_obj_t *screen = emp_window_screen(item->view.window);
    lv_obj_set_scrollable(screen, false); /* A scroll bar would cover a box. */
    lv_obj_t *label = lv_label_create(screen);
    emp_check(emp_style_apply(label, &style) == EMP_OK, "the label accepts the style");
    lv_label_set_text(label, "Vulkan");
    lv_obj_set_pos(label, 80, 5);
}

static void close_item(item_t *item)
{
    emp_window_t *window = item->view.window;
    item->view.window = NULL; /* A callback of the window can open or close this item again. */
    emp_check(emp_window_close(window) == EMP_OK, "a window closes");
}

static void change_scale(const item_t *item)
{
    static const float scales[] = {1.0F, 1.25F, 1.5F, 2.0F};
    const emp_input_t input = {.kind = EMP_INPUT_SCALE, .scale = scales[random_number(4)]};
    emp_check(emp_window_input(item->view.window, &input) == EMP_OK, "a window changes its scale");
}

/* --- Callbacks --- */

static void switch_item(lv_timer_t *timer)
{
    item_t *item = lv_timer_get_user_data(timer);
    if (item->view.window != NULL) {
        close_item(item);
    } else {
        open_item(item);
    }
}

static void switch_in_timer(item_t *item)
{
    lv_timer_set_repeat_count(lv_timer_create(switch_item, 1, item), 1);
    emp_test_run_window(10);
}

/* The widgets of a window send this event while the window closes. */
static void close_at_delete(lv_event_t *event)
{
    item_t *item = lv_event_get_user_data(event);
    if (item->view.window != NULL) {
        close_item(item);
    }
}

static void close_two(item_t *item)
{
    emp_check(lv_obj_add_event_cb(item->view.boxes[0], close_at_delete, LV_EVENT_DELETE, random_item()) != NULL,
              "the box accepts a callback");
    close_item(item);
}

/* The callback runs while the display gets its new size. The app draws no frame between the two. */
static void close_in_resize(item_t *item)
{
    emp_check(lv_display_add_event_cb(item->view.display, close_at_delete, LV_EVENT_RESOLUTION_CHANGED, item) != NULL,
              "the display accepts a callback");
    change_scale(item);
}

static void do_step(void)
{
    item_t *item = random_item();
    if (item->view.window == NULL) {
        if (random_number(2) == 0) {
            open_item(item);
        } else {
            switch_in_timer(item);
        }
        return;
    }
    switch (random_number(9)) {
    case 0:
        close_item(item);
        break;
    case 1:
        switch_in_timer(item);
        break;
    case 2:
        close_two(item);
        break;
    case 3:
        close_in_resize(item);
        break;
    case 4:
    case 5:
        change_size(item);
        break;
    case 6:
    case 7:
        change_scale(item);
        break;
    default:
        emp_test_set_color(&item->view, random_number(TEST_BOX_COUNT), (uint32_t)random_number(0x1000000));
        break;
    }
}

/* --- Checks --- */

static void look_at_all(void)
{
    bool correct = true;
    for (int i = 0; i < EMP_WINDOWS_MAX; i++) {
        correct = (items[i].view.window == NULL || emp_test_shows(&items[i].view)) && correct;
    }
    emp_check(correct, "each open window shows its own UI");
    emp_check(spy->open_swapchains == count_open(), "each open window has one swapchain, and a closed window has none");
}

static void check_shared_objects(unsigned int textures)
{
    emp_check(spy->devices == 1U, "all windows use one GPU device");
    emp_check(spy->textures == textures, "all windows use one glyph texture");
}

static void check_limit(void)
{
    emp_window_t *window = NULL;
    for (int i = 0; i < EMP_WINDOWS_MAX; i++) {
        if (items[i].view.window == NULL) {
            open_item(&items[i]);
        }
    }
    emp_check(emp_window_open(NULL, &window) == EMP_ERROR_LIMIT_REACHED, "one more window is an error");
    look_at_all();
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    spy = emp_test_start_vulkan_app();
    if (spy == NULL) {
        return emp_check_exit_code();
    }
    for (int i = 0; i < EMP_WINDOWS_MAX; i++) {
        items[i].number = i;
    }
    open_item(&items[0]);
    look_at_all();
    const unsigned int textures = spy->textures;
    emp_check(textures > 0U, "the text of the first window makes the glyph texture");
    check_limit();
    check_shared_objects(textures);
    for (int i = 1; i <= STEPS; i++) {
        do_step();
        if (random_number(3) > 0) {
            emp_test_run_window((uint32_t)random_number(20));
        }
        if (i % STEPS_PER_LOOK == 0) {
            look_at_all();
        }
    }
    check_limit();
    check_shared_objects(textures);
    for (int i = 0; i < EMP_WINDOWS_MAX * 2; i++) { /* Some windows stay open until the app stops. */
        item_t *item = random_item();
        if (item->view.window != NULL) {
            close_item(item);
        }
    }
    look_at_all();
    emp_test_stop_vulkan_app();
    return emp_check_exit_code();
}
