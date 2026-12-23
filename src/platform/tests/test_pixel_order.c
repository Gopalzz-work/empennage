/* The app reads the pixel order from the font settings of the user. */

#include "font_settings.h"
#include "real_window.h"

#include <emp_internal/vulkan_surface.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

static emp_window_t *open_window(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(&(emp_window_desc_t){.title = "Empennage test", .width = 200, .height = 100}, &window) ==
                  EMP_OK,
              "a window opens");
    return window;
}

static emp_subpixel_t order_of(const emp_window_t *window)
{
    return emp_display_pixel_order(lv_obj_get_display(emp_window_screen(window)));
}

static void check_settings(void)
{
    static const struct {
        font_settings_t settings;
        emp_subpixel_t order;
    } cases[] = {
        {FONT_SETTINGS_RGB, EMP_SUBPIXEL_RGB},
        {FONT_SETTINGS_BGR, EMP_SUBPIXEL_BGR},
        {FONT_SETTINGS_NO_ORDER, EMP_SUBPIXEL_OFF},
        {FONT_SETTINGS_SMOOTHING_OFF, EMP_SUBPIXEL_OFF},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        font_settings_use(cases[i].settings);
        emp_test_start_window_app();
        const emp_subpixel_t expected = font_settings_can_apply() ? cases[i].order : EMP_SUBPIXEL_OFF;
        emp_check(order_of(open_window()) == expected, "the window has the order of the settings");
        emp_check(emp_stop() == EMP_OK, "the app stops");
    }
}

/* The user changes the settings in a different window and then returns to the app. */
static void check_change(void)
{
    if (!font_settings_are_live) {
        return;
    }
    font_settings_use(FONT_SETTINGS_BGR);
    emp_test_start_window_app();
    const emp_window_t *window = open_window();
    font_settings_use(FONT_SETTINGS_NO_ORDER);
    SDL_Event event = {
        .window = {.type = SDL_EVENT_WINDOW_FOCUS_GAINED, .windowID = SDL_GetWindowID(emp_test_system_window())},
    };
    emp_check(SDL_PushEvent(&event), "SDL3 accepts the event");
    emp_test_run_window(50);
    emp_check(order_of(window) == EMP_SUBPIXEL_OFF, "the window has the new settings");
    emp_check(emp_stop() == EMP_OK, "the app stops");
}

/* The app knows the order, or the app turns off subpixel text. */
static void check_configuration(void)
{
    static const emp_subpixel_t orders[] = {EMP_SUBPIXEL_OFF, EMP_SUBPIXEL_RGB, EMP_SUBPIXEL_BGR};
    font_settings_use(FONT_SETTINGS_RGB);
    for (size_t i = 0; i < sizeof(orders) / sizeof(orders[0]); i++) {
        const emp_config_t config = {.renderer = EMP_RENDERER_SOFTWARE, .subpixel_text = orders[i]};
        emp_check(emp_start(&config) == EMP_OK, "the app starts");
        emp_check(order_of(open_window()) == orders[i], "the configuration is stronger than the settings");
        emp_check(emp_stop() == EMP_OK, "the app stops");
    }
}

int main(void)
{
    if (!emp_test_has_monitor()) {
        return emp_check_exit_code();
    }
    check_settings();
    check_change();
    check_configuration();
    font_settings_end();
    return emp_check_exit_code();
}
