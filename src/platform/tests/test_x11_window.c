/* A different X11 program acts as the user and as the window manager: it moves the mouse, presses keys, changes the size
 * and closes the window. It reads the image from the X server. Thus the test includes the X11 code of SDL3.
 * The test needs the keyboard focus. Xvfb gives it, because Xvfb has no window manager. */

#include "real_window.h"

#include <empennage/display.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XTest.h>
#include <X11/keysym.h>

#include <stdlib.h>
#include <string.h>

enum { EVENT_TIME = 100 /* milliseconds */ };

typedef struct user {
    Display *display; /* a second connection to the X server */
    Window window;
    int x; /* The position of the window on the monitor */
    int y;
} user_t;

typedef struct ui {
    lv_obj_t *button;
    lv_obj_t *list;
    lv_obj_t *text_area;
    unsigned int clicks;
} ui_t;

static void count_click(lv_event_t *event)
{
    ui_t *ui = lv_event_get_user_data(event);
    ui->clicks++;
}

static void make_ui(ui_t *ui, lv_obj_t *screen)
{
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x2040C0), 0);
    ui->button = lv_button_create(screen);
    lv_obj_set_size(ui->button, 100, 40);
    ui->list = lv_obj_create(screen);
    lv_obj_remove_style_all(ui->list);
    lv_obj_set_pos(ui->list, 0, 50);
    lv_obj_set_size(ui->list, 100, 50);
    lv_obj_t *content = lv_obj_create(ui->list);
    lv_obj_set_size(content, 50, 2000);
    ui->text_area = lv_textarea_create(screen);
    lv_obj_set_pos(ui->text_area, 0, 110);
    for (lv_indev_t *device = lv_indev_get_next(NULL); device != NULL; device = lv_indev_get_next(device)) {
        if (lv_indev_get_type(device) == LV_INDEV_TYPE_KEYPAD) {
            lv_group_add_obj(lv_indev_get_group(device), ui->button);
            lv_group_add_obj(lv_indev_get_group(device), ui->text_area);
        }
    }
    emp_check(lv_obj_add_event_cb(ui->button, count_click, LV_EVENT_CLICKED, ui) != NULL, "the button accepts a callback");
}

/* --- The user --- */

/* Lets the X server and the app handle the events. */
static void finish(const user_t *user)
{
    (void)XSync(user->display, False);
    emp_test_run_window(EVENT_TIME);
}

static void move_mouse(const user_t *user, int x, int y)
{
    emp_check(XTestFakeMotionEvent(user->display, -1, user->x + x, user->y + y, CurrentTime) != 0, "the mouse moves");
    finish(user);
}

static void press_button(const user_t *user, unsigned int button)
{
    emp_check(XTestFakeButtonEvent(user->display, button, True, CurrentTime) != 0 &&
                  XTestFakeButtonEvent(user->display, button, False, CurrentTime) != 0,
              "the user presses a mouse button");
    finish(user);
}

static void press_key(const user_t *user, KeySym key, bool down)
{
    emp_check(XTestFakeKeyEvent(user->display, XKeysymToKeycode(user->display, key), down ? True : False,
                                CurrentTime) != 0,
              "the user presses a key");
    finish(user);
}

static void type_key(const user_t *user, KeySym key)
{
    press_key(user, key, true);
    press_key(user, key, false);
}

/* --- Checks --- */

/* The X server of a Wayland desktop does not move the mouse for a different program. */
static bool is_wayland(Display *display)
{
    int code = 0;
    int event = 0;
    int error = 0;
    return XQueryExtension(display, "XWAYLAND", &code, &event, &error) == True;
}

static bool has_focus(void)
{
    for (int i = 0; i < 20 && SDL_GetKeyboardFocus() == NULL; i++) {
        emp_test_run_window(EVENT_TIME);
    }
    return SDL_GetKeyboardFocus() != NULL;
}

static bool shows_color(const user_t *user, int x, int y, unsigned long color)
{
    XImage *image = XGetImage(user->display, user->window, x, y, 1, 1, AllPlanes, ZPixmap);
    if (image == NULL) {
        return false;
    }
    const unsigned long pixel = XGetPixel(image, 0, 0) & 0xFFFFFFUL;
    (void)XDestroyImage(image);
    return pixel == color;
}

static void check_input(const user_t *user, const ui_t *ui)
{
    move_mouse(user, 20, 20);
    emp_check(lv_obj_has_state(ui->button, LV_STATE_HOVERED), "the widget below the mouse has the hover state");
    press_button(user, Button1);
    emp_check(ui->clicks == 1U, "the button receives the click");
    move_mouse(user, 20, 70);
    press_button(user, Button5);
    emp_check(lv_obj_get_scroll_y(ui->list) > 0, "a turn of the mouse wheel moves the list");

    lv_group_focus_obj(ui->button);
    type_key(user, XK_Tab);
    emp_check(lv_obj_has_state(ui->text_area, LV_STATE_FOCUSED), "the Tab key moves the focus");
    type_key(user, XK_a);
    press_key(user, XK_Shift_L, true);
    type_key(user, XK_a);
    press_key(user, XK_Shift_L, false);
    type_key(user, XK_space);
    type_key(user, XK_b);
    type_key(user, XK_BackSpace);
    emp_check(strcmp(lv_textarea_get_text(ui->text_area), "aA ") == 0, "the text reaches the widget");
}

static void check_size(const user_t *user, lv_display_t *display)
{
    emp_check(shows_color(user, 319, 239, 0x2040C0), "the X server has the image of the UI");
    emp_check(XResizeWindow(user->display, user->window, 500, 400) != 0, "the user changes the size");
    finish(user);
    finish(user);
    emp_check(lv_display_get_horizontal_resolution(display) == 500 && lv_display_get_vertical_resolution(display) == 400,
              "the display gets the new size");
    emp_check(shows_color(user, 499, 399, 0x2040C0), "the UI fills the new size");
}

static void check_close(const user_t *user)
{
    XEvent event = {
        .xclient = {.type = ClientMessage,
                    .window = user->window,
                    .message_type = XInternAtom(user->display, "WM_PROTOCOLS", False),
                    .format = 32,
                    .data.l = {(long)XInternAtom(user->display, "WM_DELETE_WINDOW", False), CurrentTime}},
    };
    emp_check(XSendEvent(user->display, user->window, False, NoEventMask, &event) != 0, "the user closes the window");
    (void)XSync(user->display, False);
    emp_check(emp_run() == EMP_OK && emp_test_system_window() == NULL, "the window closes, and emp_run ends");
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    ui_t ui = {0};
    emp_window_t *window = NULL;
    emp_check(SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "x11"), "SDL3 accepts the hint for X11");
    emp_check(emp_start(&(emp_config_t){.renderer = EMP_RENDERER_SOFTWARE}) == EMP_OK, "the app starts");
    emp_check(emp_window_open(&(emp_window_desc_t){.title = "Empennage X11 test", .width = 320, .height = 240},
                              &window) == EMP_OK,
              "a window opens");
    lv_display_t *display = lv_obj_get_display(emp_window_screen(window));
    make_ui(&ui, emp_window_screen(window));

    user_t user = {.display = XOpenDisplay(NULL)};
    if (user.display == NULL || is_wayland(user.display) || !has_focus() || emp_display_scale(display) != 1.0f) {
        emp_check(getenv("CI") == NULL, "CI has an X server that is sufficient for this test");
        emp_check_skip("The test needs an X server without Wayland, the keyboard focus and a scale of 1.");
    } else {
        SDL_Window *system_window = emp_test_system_window();
        user.window = (Window)SDL_GetNumberProperty(SDL_GetWindowProperties(system_window),
                                                    SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
        emp_check(SDL_GetWindowPosition(system_window, &user.x, &user.y), "the position is known");
        check_input(&user, &ui);
        check_size(&user, display);
        check_close(&user);
    }
    if (user.display != NULL) {
        (void)XCloseDisplay(user.display);
    }
    emp_check(emp_stop() == EMP_OK, "the app stops");
    return emp_check_exit_code();
}
