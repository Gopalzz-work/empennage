/* The keyboard focus of two windows of the system. The keys come from SDL3 and reach only their own window. */

#include "real_window.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

typedef struct ui {
    emp_window_t *window;
    SDL_WindowID id;
    lv_obj_t *buttons[3];
    unsigned int inputs; /* keys and clicks of all buttons */
} ui_t;

static void count_input(lv_event_t *event)
{
    ui_t *ui = lv_event_get_user_data(event);
    ui->inputs++;
}

static SDL_WindowID find_window(const char *title)
{
    int count = 0;
    SDL_WindowID id = 0;
    SDL_Window **windows = SDL_GetWindows(&count);
    for (int i = 0; windows != NULL && i < count; i++) {
        id = SDL_strcmp(SDL_GetWindowTitle(windows[i]), title) == 0 ? SDL_GetWindowID(windows[i]) : id;
    }
    SDL_free(windows);
    return id;
}

static void open_ui(ui_t *ui, const char *title)
{
    *ui = (ui_t){0};
    emp_check(emp_window_open(&(emp_window_desc_t){.title = title, .width = 200, .height = 120}, &ui->window) == EMP_OK,
              "a window opens");
    ui->id = find_window(title);
    emp_check(ui->id != 0U, "the system has the window");
    for (int i = 0; i < 3; i++) {
        lv_obj_t *button = lv_button_create(emp_window_screen(ui->window));
        lv_obj_set_pos(button, 0, i * 40);
        lv_obj_set_size(button, 100, 30);
        lv_group_add_obj(emp_window_focus_group(ui->window), button);
        emp_check(lv_obj_add_event_cb(button, count_input, LV_EVENT_KEY, ui) != NULL &&
                      lv_obj_add_event_cb(button, count_input, LV_EVENT_CLICKED, ui) != NULL,
                  "the button accepts callbacks");
        ui->buttons[i] = button;
    }
    emp_test_run_window(20);
}

static void push(SDL_Event event)
{
    emp_check(SDL_PushEvent(&event), "SDL3 accepts an event");
    emp_test_run_window(1);
}

static void press_key(const ui_t *ui, SDL_Keycode key, SDL_Keymod modifiers)
{
    SDL_Event event = {
        .key = {.type = SDL_EVENT_KEY_DOWN, .windowID = ui->id, .key = key, .mod = modifiers, .down = true},
    };
    push(event);
    event.type = SDL_EVENT_KEY_UP;
    event.key.down = false;
    push(event);
}

static bool keys_do_nothing(ui_t *ui)
{
    ui->inputs = 0;
    press_key(ui, SDLK_RETURN, 0);
    press_key(ui, SDLK_SPACE, 0);
    push((SDL_Event){.text = {.type = SDL_EVENT_TEXT_INPUT, .windowID = ui->id, .text = " "}});
    return ui->inputs == 0U;
}

/* Returns the number of the button with a focus ring, or -1. */
static int ring(const ui_t *ui)
{
    int found = -1;
    for (int i = 0; i < 3; i++) {
        found = lv_obj_has_state(ui->buttons[i], LV_STATE_FOCUS_KEY) ? i : found;
    }
    return found;
}

static void hide_target(lv_event_t *event)
{
    lv_obj_set_hidden(lv_event_get_current_target_obj(event), true);
}

/* A slow app handles the press and the release in one step. */
static void check_fast_click(const ui_t *ui)
{
    lv_obj_t *button = ui->buttons[0];
    emp_check(lv_obj_add_event_cb(button, hide_target, LV_EVENT_CLICKED, NULL) != NULL, "the button accepts a callback");
    SDL_Event event = {
        .button = {.type = SDL_EVENT_MOUSE_BUTTON_DOWN, .windowID = ui->id, .button = SDL_BUTTON_LEFT, .down = true,
                   .x = 5, .y = 5},
    };
    emp_check(SDL_PushEvent(&event), "SDL3 accepts an event");
    event.type = SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.down = false;
    push(event);
    emp_check(lv_obj_is_hidden(button), "the click hides the button");
    emp_check(!lv_obj_has_state(ui->buttons[1], LV_STATE_FOCUSED), "the next button does not get the focus");
    press_key(ui, SDLK_TAB, 0);
    emp_check(ring(ui) == 1, "Tab continues after the hidden button");
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    ui_t first;
    ui_t second;
    emp_test_start_window_app();
    open_ui(&first, "Empennage focus test 1");
    open_ui(&second, "Empennage focus test 2");
    emp_check(ring(&first) == -1 && keys_do_nothing(&first), "a new window has no focus, and Enter and Space do nothing");
    press_key(&first, SDLK_TAB, 0);
    emp_check(ring(&first) == 0 && ring(&second) == -1, "the first Tab shows the ring only in its window");
    emp_check(keys_do_nothing(&second) && !keys_do_nothing(&first), "only the window with a ring uses the keys");
    press_key(&second, SDLK_TAB, SDL_KMOD_LSHIFT);
    emp_check(ring(&second) == 2 && ring(&first) == 0, "the first Shift+Tab goes to the last button of its window");
    lv_obj_set_hidden(second.buttons[2], true);
    emp_check(keys_do_nothing(&second) && ring(&first) == 0, "a hidden button gets no key");
    press_key(&second, SDLK_TAB, SDL_KMOD_LSHIFT);
    emp_check(ring(&second) == 1 && ring(&first) == 0, "Shift+Tab continues before the hidden button");
    emp_check(emp_window_close(second.window) == EMP_OK, "the second window closes");
    press_key(&first, SDLK_TAB, 0);
    emp_check(ring(&first) == 1, "the first window keeps its focus");
    check_fast_click(&first);
    emp_check(emp_stop() == EMP_OK, "the app stops");
    return emp_check_exit_code();
}
