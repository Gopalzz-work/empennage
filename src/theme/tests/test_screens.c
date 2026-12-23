/* Each window and each screen has the background and the text color of the active theme. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

static const emp_theme_t sand = {
    .name = "sand",
    .tokens = {.color.background = EMP_RGB(0xF5E6C8), .color.foreground = EMP_RGB(0x402010)},
};

static uint32_t rgb_of(lv_color_t color)
{
    return (uint32_t)color.red << 16U | (uint32_t)color.green << 8U | color.blue;
}

static uint32_t background(const lv_obj_t *object)
{
    return rgb_of(lv_obj_get_style_bg_color(object, LV_PART_MAIN));
}

static uint32_t text_color(const lv_obj_t *object)
{
    return rgb_of(lv_obj_get_style_text_color(object, LV_PART_MAIN));
}

static bool has_colors(const lv_obj_t *screen, uint32_t back, uint32_t text)
{
    return background(screen) == back && text_color(screen) == text &&
           lv_obj_get_style_bg_opa(screen, LV_PART_MAIN) == LV_OPA_COVER;
}

static bool is_light(const lv_obj_t *screen)
{
    return has_colors(screen, 0xFFFFFF, 0x09090B);
}

static bool is_sand(const lv_obj_t *screen)
{
    return has_colors(screen, 0xF5E6C8, 0x402010);
}

static void set_theme(const emp_theme_t *theme)
{
    emp_check(emp_theme_set(theme) == EMP_OK, "the app accepts the theme");
}

static void check_screens(void)
{
    static const emp_window_desc_t small = {.width = 200, .height = 100};
    emp_window_t *second = NULL;
    emp_window_t *third = NULL;
    emp_check(emp_window_open(&small, &second) == EMP_OK, "a second window opens");
    lv_obj_t *screen = lv_obj_create(NULL);
    const lv_obj_t *label = lv_label_create(emp_test_screen());
    const lv_obj_t *box = lv_obj_create(emp_test_screen());
    const uint32_t box_background = background(box);
    emp_check(is_light(emp_test_screen()) && is_light(emp_window_screen(second)), "each window has the light colors");
    emp_check(is_light(screen), "a new screen has the light colors");

    set_theme(&sand);
    emp_check(is_sand(emp_test_screen()) && is_sand(emp_window_screen(second)), "the windows follow the theme");
    emp_check(is_sand(screen), "a screen that is not active follows the theme");
    emp_check(text_color(label) == 0x402010, "a label on the window inherits the text color");
    emp_check(background(box) == box_background, "a widget on a screen keeps its background");
    emp_check(emp_window_open(&small, &third) == EMP_OK && is_sand(emp_window_screen(third)),
              "a window that opens later has the active theme");

    lv_obj_delete(screen);
    emp_check(emp_window_close(second) == EMP_OK && emp_window_close(third) == EMP_OK, "the windows close");
    lv_obj_clean(emp_test_screen());
    set_theme(&emp_theme_light);
}

static void check_app_styles(void)
{
    static const emp_style_t red = {.bg = EMP_RED_500};
    static const emp_style_t card = {.bg = EMP_PRIMARY, .text_color = EMP_PRIMARY_FOREGROUND};
    lv_obj_t *first = lv_obj_create(NULL);
    lv_obj_t *second = lv_obj_create(NULL);
    lv_obj_t *local = lv_obj_create(NULL);
    lv_obj_t *plain = lv_obj_create(NULL);
    emp_check(emp_style_apply(first, &red) == EMP_OK && emp_style_apply(second, &card) == EMP_OK,
              "a screen accepts a style");
    lv_obj_set_style_bg_color(local, lv_color_hex(0xABCDEF), LV_PART_MAIN);
    lv_obj_remove_style_all(plain);
    set_theme(&sand);
    emp_check(emp_test_resize(400, 300) == EMP_OK && emp_test_run(20) == EMP_OK, "the window gets a new size");
    emp_check(background(first) == 0xFB2C36 && text_color(first) == 0x402010,
              "a style of the app is stronger, and the other values come from the theme");
    emp_check(background(second) == 0x155DFC && text_color(second) == 0xFFFFFF, "a style can use other tokens");
    emp_check(background(local) == 0xABCDEF, "a local LVGL style is stronger");
    emp_check(lv_obj_get_style_bg_opa(plain, LV_PART_MAIN) == LV_OPA_TRANSP, "an app can remove the background");
    emp_check(emp_style_remove(first, &red) == EMP_OK && is_sand(first), "without its style, the screen has the theme");
    lv_obj_delete(first);
    lv_obj_delete(second);
    lv_obj_delete(local);
    lv_obj_delete(plain);
    set_theme(&emp_theme_light);
}

static void check_layers(void)
{
    lv_display_t *display = lv_obj_get_display(emp_test_screen());
    const lv_obj_t *top = lv_display_get_layer_top(display);
    const lv_obj_t *system = lv_display_get_layer_sys(display);
    set_theme(&sand);
    emp_check(emp_test_resize(320, 240) == EMP_OK && emp_test_run(20) == EMP_OK, "the window gets a new size");
    emp_check(lv_obj_get_style_bg_opa(top, LV_PART_MAIN) == LV_OPA_TRANSP &&
                  lv_obj_get_style_bg_opa(system, LV_PART_MAIN) == LV_OPA_TRANSP,
              "the top layer and the system layer are transparent");
    set_theme(&emp_theme_light);
}

/* --- The LVGL theme of the app --- */

static void apply_app_theme(lv_theme_t *theme, lv_obj_t *object)
{
    (void)theme;
    if (lv_obj_get_parent(object) == NULL) {
        lv_obj_set_style_bg_color(object, lv_color_hex(0x00FF00), LV_PART_MAIN);
    }
}

static void check_app_theme(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(NULL, &window) == EMP_OK, "a window opens");
    lv_obj_t *screen = emp_window_screen(window);
    lv_display_t *display = lv_obj_get_display(screen);
    emp_check(lv_theme_get_font_normal(screen) != NULL && lv_theme_get_font_large(screen) != NULL,
              "a widget can read the fonts of the LVGL theme");
    lv_theme_t *theme = lv_theme_create();
    lv_theme_set_apply_cb(theme, apply_app_theme);
    lv_display_set_theme(display, theme);
    lv_theme_apply(screen);
    set_theme(&sand);
    emp_check(lv_display_get_theme(display) == theme && background(screen) == 0x00FF00,
              "the app can select its own LVGL theme for a window");
    emp_check(is_sand(emp_test_screen()), "the other window keeps the theme of Empennage");
    emp_check(emp_window_close(window) == EMP_OK, "the window closes");
    lv_theme_delete(theme);
    set_theme(&emp_theme_light);
}

int main(void)
{
    for (int start = 0; start < 2; start++) {
        emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
        check_screens();
        check_app_styles();
        check_layers();
        check_app_theme();
        emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    }
    return emp_check_exit_code();
}
