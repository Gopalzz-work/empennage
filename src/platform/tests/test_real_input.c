/* Events of SDL3 reach the widgets in a window of the system: mouse, mouse wheel, touch, keyboard and text. */

#include "real_window.h"

#include <empennage/display.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#include <string.h>

typedef struct ui {
    lv_display_t *display;
    lv_obj_t *button;
    lv_obj_t *list;
    lv_obj_t *text_area;
    unsigned int clicks;
    uint32_t last_key;
    uint32_t last_modifiers;
    bool last_repeated;
} ui_t;

static void count_click(lv_event_t *event)
{
    ui_t *ui = lv_event_get_user_data(event);
    ui->clicks++;
}

static void record_key(lv_event_t *event)
{
    ui_t *ui = lv_event_get_user_data(event);
    ui->last_key = lv_event_get_key(event);
    ui->last_modifiers = emp_key_modifiers();
    ui->last_repeated = emp_key_is_repeated();
}

/* Sizes and positions are in display pixels. */
static lv_obj_t *make_box(lv_obj_t *parent, int32_t y, int32_t height)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_set_pos(box, 0, y);
    lv_obj_set_size(box, 100, height);
    return box;
}

static void make_ui(ui_t *ui, lv_obj_t *screen)
{
    ui->display = lv_obj_get_display(screen);
    ui->button = make_box(screen, 0, 40);
    ui->list = make_box(screen, 50, 50);
    (void)make_box(ui->list, 0, 2000);
    ui->text_area = lv_textarea_create(screen);
    lv_obj_set_pos(ui->text_area, 0, 110);
    lv_group_t *group = NULL;
    for (lv_indev_t *device = lv_indev_get_next(NULL); device != NULL; device = lv_indev_get_next(device)) {
        group = lv_indev_get_type(device) == LV_INDEV_TYPE_KEYPAD ? lv_indev_get_group(device) : group;
    }
    lv_group_add_obj(group, ui->button);
    lv_group_add_obj(group, ui->text_area);
    emp_check(lv_obj_add_event_cb(ui->button, count_click, LV_EVENT_CLICKED, ui) != NULL &&
                  lv_obj_add_event_cb(ui->button, record_key, LV_EVENT_KEY, ui) != NULL,
              "the button accepts callbacks");
    emp_test_run_window(50);
}

/* --- The user --- */

/* Puts the event into the queue and lets the app handle it. */
static void push(SDL_Event event)
{
    emp_check(SDL_PushEvent(&event), "SDL3 accepts an event");
    emp_test_run_window(1);
}

static SDL_WindowID window_id(void)
{
    return SDL_GetWindowID(emp_test_system_window());
}

/* The position is in display pixels, but SDL3 uses its own unit. */
static float to_units(float pixels)
{
    return pixels / SDL_GetWindowPixelDensity(emp_test_system_window());
}

static void move_mouse(float x, float y)
{
    push((SDL_Event){
        .motion = {.type = SDL_EVENT_MOUSE_MOTION, .windowID = window_id(), .x = to_units(x), .y = to_units(y)},
    });
}

static void press_button(Uint8 button, bool down)
{
    push((SDL_Event){
        .button = {.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP,
                   .windowID = window_id(),
                   .button = button,
                   .down = down,
                   .x = to_units(10),
                   .y = to_units(10)},
    });
}

/* x and y are display pixels. */
static void touch(SDL_EventType type, SDL_TouchID device, SDL_FingerID finger, float x, float y)
{
    int width = 0;
    int height = 0;
    emp_check(SDL_GetWindowSizeInPixels(emp_test_system_window(), &width, &height), "the size of the window is known");
    push((SDL_Event){
        .tfinger = {.type = type,
                    .windowID = window_id(),
                    .touchID = device,
                    .fingerID = finger,
                    .x = x / (float)width,
                    .y = y / (float)height},
    });
}

/* SDL3 also sends the mouse events of the first finger. */
static void press_with_finger_as_mouse(bool down)
{
    push((SDL_Event){
        .motion = {.type = SDL_EVENT_MOUSE_MOTION, .windowID = window_id(), .which = SDL_TOUCH_MOUSEID, .x = 1, .y = 1},
    });
    push((SDL_Event){
        .button = {.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP,
                   .windowID = window_id(),
                   .which = SDL_TOUCH_MOUSEID,
                   .button = SDL_BUTTON_LEFT,
                   .down = down,
                   .x = 1,
                   .y = 1},
    });
}

static void press_key(SDL_Keycode key, SDL_Keymod modifiers)
{
    SDL_Event event = {
        .key = {.type = SDL_EVENT_KEY_DOWN, .windowID = window_id(), .key = key, .mod = modifiers, .down = true},
    };
    push(event);
    event.type = SDL_EVENT_KEY_UP;
    event.key.down = false;
    push(event);
}

static void type_text(const char *text)
{
    push((SDL_Event){.text = {.type = SDL_EVENT_TEXT_INPUT, .windowID = window_id(), .text = text}});
}

/* --- Checks --- */

static void check_mouse(ui_t *ui)
{
    move_mouse(10, 10);
    emp_check(lv_obj_has_state(ui->button, LV_STATE_HOVERED), "the widget below the mouse has the hover state");
    press_button(SDL_BUTTON_RIGHT, true);
    emp_check(!lv_obj_has_state(ui->button, LV_STATE_PRESSED), "the right button does not press a widget");
    press_button(SDL_BUTTON_RIGHT, false);
    press_button(SDL_BUTTON_LEFT, true);
    emp_check(lv_obj_has_state(ui->button, LV_STATE_PRESSED), "the left button presses the widget");
    press_button(SDL_BUTTON_LEFT, false);
    emp_check(ui->clicks == 1U, "the user clicks one time");
    push((SDL_Event){.window = {.type = SDL_EVENT_WINDOW_MOUSE_LEAVE, .windowID = window_id()}});
    emp_check(!lv_obj_has_state(ui->button, LV_STATE_HOVERED), "the hover state ends when the mouse leaves the window");
}

static void check_touch(ui_t *ui)
{
    enum { SCREEN = 5, OTHER_SCREEN = 6 };
    ui->clicks = 0;
    press_with_finger_as_mouse(true);
    emp_check(!lv_obj_has_state(ui->button, LV_STATE_PRESSED), "the mouse events of a finger have no effect");
    touch(SDL_EVENT_FINGER_DOWN, SCREEN, 1, 99, 39);
    emp_check(lv_obj_has_state(ui->button, LV_STATE_PRESSED), "a finger presses the widget below it");
    touch(SDL_EVENT_FINGER_DOWN, SCREEN, 2, 10, 10);
    touch(SDL_EVENT_FINGER_DOWN, OTHER_SCREEN, 1, 10, 10);
    touch(SDL_EVENT_FINGER_MOTION, OTHER_SCREEN, 1, 12, 10);
    touch(SDL_EVENT_FINGER_UP, OTHER_SCREEN, 1, 12, 10);
    emp_check(ui->clicks == 0U && lv_obj_has_state(ui->button, LV_STATE_PRESSED), "other fingers have no effect");
    touch(SDL_EVENT_FINGER_MOTION, SCREEN, 1, 98, 38);
    press_with_finger_as_mouse(false);
    touch(SDL_EVENT_FINGER_UP, SCREEN, 1, 98, 38);
    emp_check(ui->clicks == 1U, "the first finger clicks when it leaves before the second one");
    touch(SDL_EVENT_FINGER_MOTION, SCREEN, 2, 12, 10);
    touch(SDL_EVENT_FINGER_UP, SCREEN, 2, 12, 10);
    emp_check(ui->clicks == 1U && !lv_obj_has_state(ui->button, LV_STATE_HOVERED), "the second finger clicks nothing");

    touch(SDL_EVENT_FINGER_DOWN, SCREEN, 3, 10, 10);
    touch(SDL_EVENT_FINGER_CANCELED, SCREEN, 3, 10, 10);
    emp_check(ui->clicks == 1U && !lv_obj_has_state(ui->button, LV_STATE_PRESSED), "a canceled touch is not a click");
    touch(SDL_EVENT_FINGER_DOWN, SCREEN, 3, 101, 10);
    touch(SDL_EVENT_FINGER_UP, SCREEN, 3, 101, 10);
    touch(SDL_EVENT_FINGER_DOWN, SDL_PEN_TOUCHID, 1, 10, 10);
    touch(SDL_EVENT_FINGER_UP, SDL_PEN_TOUCHID, 1, 10, 10);
    emp_check(ui->clicks == 1U, "a pen is only a mouse, because SDL3 sends both events for it");
}

static void check_wheel(const ui_t *ui)
{
    const float scale = emp_display_scale(ui->display);
    push((SDL_Event){
        .wheel = {.type = SDL_EVENT_MOUSE_WHEEL,
                  .windowID = window_id(),
                  .y = -1,
                  .mouse_x = to_units(10),
                  .mouse_y = to_units(60)},
    });
    emp_check(lv_obj_get_scroll_y(ui->list) == (int32_t)(100 * scale), "a turn down moves the list below the mouse");
}

static void check_keys(ui_t *ui)
{
    static const struct {
        SDL_Keycode key;
        SDL_Keymod modifiers;
        uint32_t expected;
    } keys[] = {
        {SDLK_LEFT, SDL_KMOD_LSHIFT, LV_KEY_LEFT}, {SDLK_RIGHT, 0, LV_KEY_RIGHT},
        {SDLK_UP, 0, LV_KEY_UP},                   {SDLK_DOWN, 0, LV_KEY_DOWN},
        {SDLK_HOME, 0, LV_KEY_HOME},               {SDLK_END, 0, LV_KEY_END},
        {SDLK_BACKSPACE, 0, LV_KEY_BACKSPACE},     {SDLK_DELETE, 0, LV_KEY_DEL},
        {SDLK_PAGEUP, 0, EMP_KEY_PAGE_UP},         {SDLK_PAGEDOWN, 0, EMP_KEY_PAGE_DOWN},
        {SDLK_C, SDL_KMOD_LCTRL, EMP_KEY_COPY},    {SDLK_X, SDL_KMOD_RCTRL, EMP_KEY_CUT},
        {SDLK_V, SDL_KMOD_LCTRL, EMP_KEY_PASTE},   {SDLK_A, SDL_KMOD_LCTRL, EMP_KEY_SELECT_ALL},
        {SDLK_F1, 0, EMP_KEY_F1},                  {SDLK_F12, 0, EMP_KEY_F12},
    };
    lv_group_focus_obj(ui->button);
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        ui->last_key = 0;
        press_key(keys[i].key, keys[i].modifiers);
        emp_check(ui->last_key == keys[i].expected, SDL_GetKeyName(keys[i].key));
    }
    press_key(SDLK_LEFT, SDL_KMOD_LSHIFT);
    emp_check(ui->last_modifiers == EMP_MODIFIER_SHIFT, "the callback can read the Shift key");
    ui->last_key = 0;
    press_key(SDLK_V, SDL_KMOD_LCTRL | SDL_KMOD_RALT);
    press_key(SDLK_V, 0);
    press_key(SDLK_S, SDL_KMOD_LCTRL);
    emp_check(ui->last_key == 0U, "only four letters with Ctrl are commands, and AltGr is not Ctrl");

    const unsigned int clicks = ui->clicks;
    press_key(SDLK_RETURN, 0);
    press_key(SDLK_KP_ENTER, 0);
    emp_check(ui->clicks == clicks + 2U, "both Enter keys click the widget with the focus");
    press_key(SDLK_TAB, 0);
    emp_check(lv_obj_has_state(ui->text_area, LV_STATE_FOCUSED), "Tab moves the focus");
    press_key(SDLK_TAB, SDL_KMOD_LSHIFT);
    emp_check(lv_obj_has_state(ui->button, LV_STATE_FOCUSED), "Shift+Tab moves the focus back");
}

/* Sends the key events of a held key. The text events are separate. */
static void hold_key(SDL_Keycode key, bool repeat)
{
    push((SDL_Event){
        .key = {.type = SDL_EVENT_KEY_DOWN, .windowID = window_id(), .key = key, .down = true, .repeat = repeat},
    });
}

static void check_held_keys(ui_t *ui)
{
    lv_group_focus_obj(ui->button);
    hold_key(SDLK_DOWN, false);
    emp_check(ui->last_key == LV_KEY_DOWN && !ui->last_repeated, "the first event of a held key is a new press");
    ui->last_key = 0;
    hold_key(SDLK_DOWN, true);
    emp_check(ui->last_key == LV_KEY_DOWN && ui->last_repeated, "the next event is a repeat, and the widget gets it");

    hold_key(SDLK_SPACE, false);
    type_text(" ");
    emp_check(ui->last_key == ' ' && !ui->last_repeated, "the first character of a held key is a new press");
    hold_key(SDLK_SPACE, true);
    type_text(" ");
    emp_check(ui->last_repeated, "the next character is a repeat");
    type_text(" ");
    emp_check(!ui->last_repeated, "a text without a key event is not a repeat");
    hold_key(SDLK_SPACE, true);
    press_key(SDLK_LSHIFT, 0);
    type_text(" ");
    emp_check(!ui->last_repeated, "the release of a key ends the repeat");
}

static void check_text(const ui_t *ui)
{
    lv_group_focus_obj(ui->text_area);
    emp_check(SDL_TextInputActive(emp_test_system_window()), "SDL3 sends the text that the user types");
    type_text("Gr\xC3\xBC\xC3\x9F");
    type_text(" 1");
    press_key(SDLK_BACKSPACE, 0);
    emp_check(strcmp(lv_textarea_get_text(ui->text_area), "Gr\xC3\xBC\xC3\x9F ") == 0, "the text reaches the widget");
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    ui_t ui = {0};
    emp_window_t *window = NULL;
    emp_test_start_window_app();
    emp_check(emp_window_open(&(emp_window_desc_t){.title = "Empennage input test", .width = 320, .height = 240},
                              &window) == EMP_OK,
              "a window opens");
    make_ui(&ui, emp_window_screen(window));
    check_mouse(&ui);
    check_touch(&ui);
    check_wheel(&ui);
    check_keys(&ui);
    check_held_keys(&ui);
    check_text(&ui);
    emp_check(emp_stop() == EMP_OK, "the app stops");
    return emp_check_exit_code();
}
