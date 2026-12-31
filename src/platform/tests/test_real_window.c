/* An app uses a window of the system. The test puts its input into the event queue of SDL3. Thus it does not move the
 * mouse of the user, and the window does not take the keyboard focus. */

#include "real_window.h"

#include <empennage/display.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

typedef struct app {
    emp_window_t *window;
    unsigned int close_requests;
    bool permits_close;
} app_t;

static bool answer_close(emp_window_t *window, void *user_data)
{
    app_t *app = user_data;
    app->close_requests += window == app->window ? 1U : 0U;
    return app->permits_close;
}

static void open_window(app_t *app)
{
    const emp_window_desc_t desc = {
        .title = "Empennage test",
        .width = 320,
        .height = 240,
        .min_width = 200,
        .on_close = answer_close,
        .user_data = app,
    };
    emp_check(emp_window_open(&desc, &app->window) == EMP_OK, "a window opens");
}

static void push_window_event(SDL_EventType type, int data)
{
    SDL_Event event = {
        .window = {.type = type, .windowID = SDL_GetWindowID(emp_test_system_window()), .data1 = data},
    };
    emp_check(SDL_PushEvent(&event), "SDL3 accepts a window event");
}

/* --- Drawing and size --- */

static bool shows_color(int x, int y, uint32_t color)
{
    SDL_Surface *surface = SDL_GetWindowSurface(emp_test_system_window());
    Uint8 red = 0;
    Uint8 green = 0;
    Uint8 blue = 0;
    const bool valid = SDL_ReadSurfacePixel(surface, x, y, &red, &green, &blue, NULL);
    return valid && ((uint32_t)red << 16U | (uint32_t)green << 8U | blue) == color;
}

static bool has_size(const lv_display_t *display, int width, int height)
{
    int system_width = 0;
    int system_height = 0;
    return SDL_GetWindowSizeInPixels(emp_test_system_window(), &system_width, &system_height) &&
           system_width == width && system_height == height &&
           lv_display_get_horizontal_resolution(display) == width && lv_display_get_vertical_resolution(display) == height;
}

static void check_drawing(const app_t *app)
{
    lv_obj_t *screen = emp_window_screen(app->window);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x2040C0), 0);
    lv_obj_t *box = lv_obj_create(screen);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, 40, 40);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(box, lv_color_hex(0x00FF00), 0);
    emp_test_run_window(100);
    emp_check(shows_color(39, 39, 0x00FF00) && shows_color(40, 40, 0x2040C0), "the window shows the widgets");

    lv_obj_set_pos(box, 20, 20);
    emp_test_run_window(100);
    emp_check(shows_color(19, 19, 0x2040C0) && shows_color(59, 59, 0x00FF00), "the window shows a change");

    emp_check(SDL_FillSurfaceRect(SDL_GetWindowSurface(emp_test_system_window()), NULL, 0), "the image is damaged");
    push_window_event(SDL_EVENT_WINDOW_EXPOSED, 0);
    emp_test_run_window(100);
    emp_check(shows_color(59, 59, 0x00FF00) && shows_color(60, 60, 0x2040C0),
              "the window draws all again if the system asks for it");
}

static void check_size(const app_t *app)
{
    const lv_display_t *display = lv_obj_get_display(emp_window_screen(app->window));
    const float scale = emp_display_scale(display);
    emp_check(scale == SDL_GetWindowDisplayScale(emp_test_system_window()), "the display has the scale of the monitor");
    const char *expected_scale = SDL_getenv("EMP_TEST_SCALE"); /* .github/run-wayland.sh sets it. */
    emp_check(expected_scale == NULL || SDL_fabs((double)scale - SDL_atof(expected_scale)) < 0.01,
              "the monitor has the scale that the caller of the test selected");
    emp_check(has_size(display, (int)SDL_roundf(320 * scale), (int)SDL_roundf(240 * scale)),
              "the window has the size of the description");

    emp_check(emp_window_set_size(app->window, 400, 300) == EMP_OK, "the app changes the size");
    const int width = (int)SDL_roundf(400 * scale);
    const int height = (int)SDL_roundf(300 * scale);
    for (int i = 0; i < 40 && !has_size(display, width, height); i++) { /* X11 and Wayland change it later. */
        emp_test_run_window(50);
    }
    emp_check(has_size(display, width, height), "the display gets the new size");
    emp_test_run_window(100);
    emp_check(shows_color(width - 1, height - 1, 0x2040C0), "the UI fills the new size");
}

/* Waits for the system, but does not run the event loop of the app. On X11 and Wayland, the window gets its size later.
 * SDL_SyncWindow waits only 100 ms on X11. This is too short if the desktop is busy. */
static bool change_size(SDL_Window *window, int width, int height)
{
    int new_width = 0;
    int new_height = 0;
    bool changed = SDL_SetWindowSize(window, width, height);
    for (int i = 0; i < 40 && changed && (new_width != width || new_height != height); i++) {
        SDL_Delay(i == 0 ? 0 : 50);
        SDL_PumpEvents();
        changed = SDL_GetWindowSize(window, &new_width, &new_height);
    }
    return changed && new_width == width && new_height == height;
}

/* While the user moves the edge of a window, Windows does not return to the event loop of the app. */
static void check_live_size(const app_t *app)
{
    const lv_display_t *display = lv_obj_get_display(emp_window_screen(app->window));
    SDL_Window *system_window = emp_test_system_window();
    int width = 0;
    int height = 0;
    emp_check(SDL_GetWindowSize(system_window, &width, &height) &&
                  change_size(system_window, width - 50, height - 50) &&
                  SDL_GetWindowSizeInPixels(system_window, &width, &height),
              "the user changes the size");
    push_window_event(SDL_EVENT_WINDOW_EXPOSED, 1);
    emp_check(has_size(display, width, height), "the display gets the size without the event loop");
    emp_check(shows_color(width - 1, height - 1, 0x2040C0), "the UI fills the size without the event loop");
}

/* --- Open and close --- */

static void check_open(const app_t *app)
{
    SDL_Window *system_window = emp_test_system_window();
    emp_check(system_window != NULL, "the system has one window");
    emp_check(SDL_strcmp(SDL_GetWindowTitle(system_window), "Empennage test") == 0, "the window has the title");
    emp_check((SDL_GetWindowFlags(system_window) & SDL_WINDOW_HIDDEN) == 0U, "the window is visible");
    emp_check((SDL_GetWindowFlags(system_window) & SDL_WINDOW_RESIZABLE) != 0U, "the user can change the size");
    int min_width = 0;
    const float scale = emp_display_scale(lv_obj_get_display(emp_window_screen(app->window)));
    emp_check(SDL_GetWindowMinimumSize(system_window, &min_width, NULL) &&
                  min_width == (int)SDL_roundf(200 * scale / SDL_GetWindowPixelDensity(system_window)),
              "the window has the minimum size of the description");
    emp_check(emp_window_set_title(app->window, "New title") == EMP_OK &&
                  SDL_strcmp(SDL_GetWindowTitle(system_window), "New title") == 0,
              "the title changes");
}

static void check_close(app_t *app)
{
    app->permits_close = false;
    push_window_event(SDL_EVENT_WINDOW_CLOSE_REQUESTED, 0);
    emp_test_run_window(50);
    emp_check(app->close_requests == 1U && emp_window_screen(app->window) != NULL, "the app can keep the window open");

    app->permits_close = true;
    push_window_event(SDL_EVENT_WINDOW_CLOSE_REQUESTED, 0);
    emp_check(emp_run() == EMP_OK, "emp_run ends when the last window closes");
    emp_check(app->close_requests == 2U && emp_window_screen(app->window) == NULL, "the window is closed");
    emp_check(emp_test_system_window() == NULL, "the system has no window");
    emp_check(emp_run() == EMP_OK, "emp_run ends immediately without a window");
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    for (int i = 0; i < 2; i++) { /* The second round shows that the first one left nothing behind. */
        app_t app = {0};
        emp_test_start_window_app();
        open_window(&app);
        check_open(&app);
        check_drawing(&app);
        check_size(&app);
        check_live_size(&app);
        check_close(&app);
        emp_check(emp_stop() == EMP_OK, "the app stops");
        emp_check(SDL_WasInit(0) == 0U, "SDL3 does not run after the stop");
    }
    return emp_check_exit_code();
}
