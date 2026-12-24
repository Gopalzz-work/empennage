/* An app uses many windows of the system at the same time. The events of SDL3 reach only their own window. */

#include "real_window.h"

#include <empennage/display.h>
#include <empennage/empennage.h>
#include <empennage/limits.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

typedef struct item {
    emp_window_t *window;
    SDL_Window *system_window;
    uint32_t color;
    unsigned int clicks;
    bool closes_at_click;
} item_t;

static void count_click(lv_event_t *event)
{
    item_t *item = lv_event_get_user_data(event);
    item->clicks++;
    if (item->closes_at_click) {
        emp_check(emp_window_close(item->window) == EMP_OK, "a callback closes its own window");
    }
}

/* The new window of the system is the one with the title. */
static SDL_Window *find_system_window(const char *title)
{
    int count = 0;
    SDL_Window *found = NULL;
    SDL_Window **windows = SDL_GetWindows(&count);
    for (int i = 0; windows != NULL && i < count; i++) {
        found = SDL_strcmp(SDL_GetWindowTitle(windows[i]), title) == 0 ? windows[i] : found;
    }
    SDL_free(windows);
    return found;
}

static void open_item(item_t *item, int number)
{
    char title[32] = "";
    (void)SDL_snprintf(title, sizeof(title), "Empennage test %d", number);
    *item = (item_t){.color = 0x102030U + (uint32_t)number * 0x0A0000U};
    emp_check(emp_window_open(&(emp_window_desc_t){.title = title, .width = 200, .height = 100}, &item->window) == EMP_OK,
              "a window opens");
    item->system_window = find_system_window(title);
    emp_check(item->system_window != NULL, "the system has the window");
    lv_obj_t *screen = emp_window_screen(item->window);
    lv_obj_set_style_bg_color(screen, lv_color_hex(item->color), 0);
    lv_obj_t *button = lv_obj_create(screen);
    lv_obj_remove_style_all(button);
    lv_obj_set_size(button, 50, 50);
    emp_check(lv_obj_add_event_cb(button, count_click, LV_EVENT_CLICKED, item) != NULL, "the button accepts a callback");
}

static bool shows_its_color(const item_t *item)
{
    SDL_Surface *surface = SDL_GetWindowSurface(item->system_window);
    Uint8 red = 0;
    Uint8 green = 0;
    Uint8 blue = 0;
    return surface != NULL && SDL_ReadSurfacePixel(surface, surface->w - 1, surface->h - 1, &red, &green, &blue, NULL) &&
           ((uint32_t)red << 16U | (uint32_t)green << 8U | blue) == item->color;
}

/* --- The user --- */

/* The events wait in the queue until the app runs. */
static void push_click(const item_t *item)
{
    SDL_Event event = {
        .button = {.type = SDL_EVENT_MOUSE_BUTTON_DOWN,
                   .windowID = SDL_GetWindowID(item->system_window),
                   .button = SDL_BUTTON_LEFT,
                   .down = true,
                   .x = 10,
                   .y = 10},
    };
    emp_check(SDL_PushEvent(&event), "SDL3 accepts an event");
    event.type = SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.down = false;
    emp_check(SDL_PushEvent(&event), "SDL3 accepts an event");
}

static void push_touch(const item_t *item, SDL_EventType type)
{
    SDL_Event event = {
        .tfinger = {.type = type, .windowID = SDL_GetWindowID(item->system_window), .touchID = 1, .fingerID = 1,
                    .x = 0.05F, .y = 0.1F},
    };
    emp_check(SDL_PushEvent(&event), "SDL3 accepts an event");
}

static void push_close(const item_t *item)
{
    SDL_Event event = {
        .window = {.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED, .windowID = SDL_GetWindowID(item->system_window)},
    };
    emp_check(SDL_PushEvent(&event), "SDL3 accepts an event");
}

/* --- Checks --- */

static void check_input(item_t *items, int count)
{
    for (int i = 0; i < count; i++) {
        push_click(&items[i]);
        push_touch(&items[i], SDL_EVENT_FINGER_DOWN);
        push_touch(&items[i], SDL_EVENT_FINGER_UP);
        emp_test_run_window(1);
        for (int k = 0; k < count; k++) {
            emp_check(items[k].clicks == (k <= i ? 2U : 0U), "only the window of the event gets the click and the touch");
        }
    }
}

static void check_size(const item_t *items)
{
    const lv_display_t *display = lv_obj_get_display(emp_window_screen(items[1].window));
    const lv_display_t *other_display = lv_obj_get_display(emp_window_screen(items[2].window));
    const int32_t old_width = lv_display_get_horizontal_resolution(other_display);
    const int32_t width = (int32_t)SDL_roundf(300 * emp_display_scale(display));
    emp_check(emp_window_set_size(items[1].window, 300, 150) == EMP_OK, "one window changes its size");
    for (int i = 0; i < 40 && lv_display_get_horizontal_resolution(display) != width; i++) {
        emp_test_run_window(50);
    }
    emp_check(lv_display_get_horizontal_resolution(display) == width, "its display gets the new size");
    emp_check(lv_display_get_horizontal_resolution(other_display) == old_width, "the other windows keep their size");
}

static void check_close(item_t *items, int count)
{
    /* The first window closes in its own callback, and more events for it wait in the queue. */
    items[0].closes_at_click = true;
    items[0].clicks = 0;
    push_click(&items[0]);
    push_click(&items[0]);
    push_close(&items[0]);
    emp_test_run_window(20);
    emp_check(items[0].clicks == 1U && emp_window_screen(items[0].window) == NULL, "a closed window gets no events");
    for (int i = 1; i < count; i++) {
        emp_check(shows_its_color(&items[i]), "the other windows stay");
    }
    emp_check(emp_window_close(items[count - 1].window) == EMP_OK && emp_window_close(items[count / 2].window) == EMP_OK,
              "windows close in any order");
    open_item(&items[0], 0);
    emp_test_run_window(50);
    emp_check(shows_its_color(&items[0]), "a new window opens");
    for (int i = 0; i < count - 1; i++) {
        if (i != count / 2) {
            push_close(&items[i]);
        }
    }
    emp_check(emp_run() == EMP_OK, "emp_run ends when the last window closes");
    int rest = -1;
    SDL_free(SDL_GetWindows(&rest));
    emp_check(rest == 0, "the system has no window");
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    static item_t items[EMP_WINDOWS_MAX];
    emp_window_t *window = NULL;
    emp_test_start_window_app();
    for (int i = 0; i < EMP_WINDOWS_MAX; i++) {
        open_item(&items[i], i);
    }
    emp_check(emp_window_open(NULL, &window) == EMP_ERROR_LIMIT_REACHED, "one more window is an error");
    emp_test_run_window(200);
    for (int i = 0; i < EMP_WINDOWS_MAX; i++) {
        emp_check(shows_its_color(&items[i]), "each window shows its own UI");
    }
    check_input(items, EMP_WINDOWS_MAX);
    check_size(items);
    check_close(items, EMP_WINDOWS_MAX);
    emp_check(emp_stop() == EMP_OK, "the app stops");
    return emp_check_exit_code();
}
