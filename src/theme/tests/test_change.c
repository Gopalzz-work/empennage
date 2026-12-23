/* A theme change updates the widgets of all windows, and the widgets stay the same. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>
#include <string.h>

static const emp_theme_t forest = {
    .name = "forest",
    .base = &emp_theme_dark,
    .tokens = {
        .color.card = EMP_RGB(0x102A1C),
        .color.primary = EMP_GREEN_600,
        .spacing = 5,
        .radius = {.sm = EMP_ZERO, .md = 10},
        .text.base = {.size = 20, .line_height = 40},
        .shadow.md = {.offset_y = 9, .blur = 7},
    },
};

static const emp_style_t panel = {
    .pad = 4, .bg = EMP_CARD, .border = 1, .border_color = EMP_BORDER, .radius = EMP_RADIUS_MD, .shadow = EMP_SHADOW_MD,
};

static void set_theme(const emp_theme_t *theme)
{
    emp_check(emp_theme_set(theme) == EMP_OK, "the app accepts the theme");
}

static lv_obj_t *add_widget(lv_obj_t *parent, const emp_style_t *style)
{
    lv_obj_t *widget = lv_obj_create(parent);
    emp_check(emp_style_apply(widget, style) == EMP_OK, "the widget accepts the style");
    return widget;
}

static uint32_t rgb_of(lv_color_t color)
{
    return (uint32_t)color.red << 16U | (uint32_t)color.green << 8U | color.blue;
}

static uint32_t background(const lv_obj_t *widget)
{
    return rgb_of(lv_obj_get_style_bg_color(widget, LV_PART_MAIN));
}

static uint32_t rgb_of_token(emp_color_t color)
{
    lv_color32_t value = {0};
    emp_check(emp_color_resolve(color, &value) == EMP_OK, "the color has a value");
    return (uint32_t)value.red << 16U | (uint32_t)value.green << 8U | value.blue;
}

static bool has_forest_panel(const lv_obj_t *widget)
{
    return background(widget) == 0x102A1C && lv_obj_get_style_pad_top(widget, LV_PART_MAIN) == 20 &&
           lv_obj_get_style_radius(widget, LV_PART_MAIN) == 10 &&
           lv_obj_get_style_shadow_offset_y(widget, LV_PART_MAIN) == 9 &&
           lv_obj_get_style_shadow_width(widget, LV_PART_MAIN) == 14;
}

static bool has_light_panel(const lv_obj_t *widget)
{
    return background(widget) == 0xFFFFFF && lv_obj_get_style_pad_top(widget, LV_PART_MAIN) == 16 &&
           lv_obj_get_style_radius(widget, LV_PART_MAIN) == 6 &&
           lv_obj_get_style_shadow_offset_y(widget, LV_PART_MAIN) == 4 &&
           lv_obj_get_style_shadow_width(widget, LV_PART_MAIN) == 12;
}

/* --- Windows --- */

static uint32_t count_new_frames(emp_window_t *window)
{
    const uint32_t before = emp_test_frame_count();
    emp_check(emp_test_select_window(window) == EMP_OK && emp_test_run(20) == EMP_OK, "the window runs");
    return emp_test_frame_count() - before;
}

static void check_windows(void)
{
    static const emp_window_desc_t small = {.width = 200, .height = 100};
    emp_window_t *second = NULL;
    emp_window_t *third = NULL;
    emp_check(emp_window_open(&small, &second) == EMP_OK, "a second window opens");
    lv_obj_t *widgets[] = {add_widget(emp_test_screen(), &panel), add_widget(emp_window_screen(second), &panel),
                           add_widget(lv_obj_create(emp_window_screen(second)), &panel)};
    emp_check(emp_test_run(100) == EMP_OK && count_new_frames(NULL) == 0U, "no window draws without a change");

    set_theme(&forest);
    emp_check(has_forest_panel(widgets[0]), "the widget in the first window has the new values");
    emp_check(has_forest_panel(widgets[1]) && has_forest_panel(widgets[2]),
              "the widgets in the second window have the new values");
    emp_check(count_new_frames(NULL) >= 2U, "each window draws the new values");
    emp_check(lv_obj_get_child_count(emp_test_screen()) == 1U && lv_obj_get_child(emp_test_screen(), 0) == widgets[0],
              "the theme change makes no new widgets");

    emp_check(emp_window_open(&small, &third) == EMP_OK, "a window opens after the change");
    lv_obj_t *late = add_widget(emp_window_screen(third), &panel);
    emp_check(has_forest_panel(late), "a widget in the new window has the values of the active theme");

    emp_check(emp_window_close(second) == EMP_OK, "the second window closes");
    set_theme(&emp_theme_light);
    emp_check(has_light_panel(widgets[0]) && has_light_panel(late), "the open windows follow the next change");
    emp_check(emp_window_close(third) == EMP_OK, "the third window closes");
    emp_check(emp_test_select_window(NULL) == EMP_OK, "the test uses the first window again");
}

/* --- Values that the change must reach, or must not change --- */

static void check_other_values(void)
{
    static const emp_style_t fixed = {.bg = EMP_BLUE_500, .border = 1, .border_color = EMP_RGB(0x123456)};
    static const emp_style_t knob = {.bg = EMP_PRIMARY};
    static const emp_style_t square = {.radius = EMP_RADIUS_SM};
    static const emp_style_t half = {.bg = EMP_PRIMARY, .bg.opacity = 50};
    lv_obj_t *widget = add_widget(emp_test_screen(), &fixed);
    lv_obj_t *local = add_widget(emp_test_screen(), &panel);
    lv_obj_set_style_bg_color(local, lv_color_hex(0xABCDEF), LV_PART_MAIN);
    lv_obj_t *slider = lv_slider_create(emp_test_screen());
    emp_check(emp_style_apply_part(slider, LV_PART_KNOB, &knob) == EMP_OK, "the knob accepts the style");
    lv_obj_t *corner = add_widget(emp_test_screen(), &square);
    lv_obj_t *see_through = add_widget(emp_test_screen(), &half);
    lv_obj_t *hidden_screen = lv_obj_create(NULL);
    emp_check(emp_style_apply(hidden_screen, &panel) == EMP_OK, "a screen that is not active accepts the style");

    set_theme(&forest);
    emp_check(background(widget) == 0x2B7FFF && rgb_of(lv_obj_get_style_border_color(widget, LV_PART_MAIN)) == 0x123456,
              "a palette color and a fixed color do not change");
    emp_check(background(local) == 0xABCDEF, "a local LVGL style stays stronger");
    emp_check(rgb_of(lv_obj_get_style_bg_color(slider, LV_PART_KNOB)) == 0x00A63E, "a part follows the theme");
    emp_check(lv_obj_get_style_radius(corner, LV_PART_MAIN) == 0, "EMP_ZERO in a theme forces 0");
    emp_check(background(see_through) == 0x00A63E && lv_obj_get_style_bg_opa(see_through, LV_PART_MAIN) == 128,
              "a token keeps the opacity of the style");
    emp_check(has_forest_panel(hidden_screen), "a screen that is not active follows the theme");
    lv_obj_delete(hidden_screen);
    set_theme(&emp_theme_light);
}

static void check_geometry(void)
{
    lv_obj_t *box = add_widget(emp_test_screen(), &panel);
    lv_obj_set_size(box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_t *child = lv_obj_create(box);
    lv_obj_set_size(child, 50, 30);
    emp_check(emp_test_run(0) == EMP_OK, "the app draws a frame");
    emp_check(lv_obj_get_width(box) == 84 && lv_obj_get_height(box) == 64, "the box has the steps of the light theme");
    set_theme(&forest);
    emp_check(emp_test_run(0) == EMP_OK, "the app draws a frame");
    emp_check(lv_obj_get_width(box) == 92 && lv_obj_get_height(box) == 72, "the box grows with a larger step");
    set_theme(&emp_theme_light);
}

/* --- Base themes --- */

static void check_base_themes(void)
{
    static const emp_theme_t birch = {.base = &forest, .tokens = {.color.card = EMP_WHITE}};
    static const emp_theme_t plain = {.tokens = {.radius.lg = 11}};
    const emp_color_t card = EMP_CARD;
    const emp_color_t primary = EMP_PRIMARY;
    const emp_color_t text = EMP_FOREGROUND;

    set_theme(&emp_theme_dark);
    const uint32_t dark_text = rgb_of_token(text);
    set_theme(&emp_theme_light);
    const uint32_t light_text = rgb_of_token(text);
    const uint32_t light_primary = rgb_of_token(primary);
    emp_check(dark_text != light_text, "the default themes have different colors");

    set_theme(&birch);
    emp_check(rgb_of_token(card) == 0xFFFFFF, "a theme is stronger than its base theme");
    emp_check(rgb_of_token(primary) == 0x00A63E, "a value that is not set comes from the base theme");
    emp_check(rgb_of_token(text) == dark_text, "a base theme can have a base theme");
    emp_check(emp_theme_tokens()->shadow.md.offset_y == 9.0f && emp_theme_tokens()->shadow.md.spread == -1.0f &&
                  emp_theme_tokens()->shadow.lg.blur == 15.0f,
              "each member of a shadow has its own base value");

    set_theme(&plain);
    emp_check(emp_theme_tokens()->radius.lg == 11.0f && rgb_of_token(primary) == light_primary &&
                  strcmp(emp_theme_tokens()->font.sans, "Inter") == 0,
              "a theme without a base theme uses the values of the light theme");
    set_theme(&emp_theme_light);
}

/* A missing value would be 0 in each theme. */
static void check_light_theme(void)
{
    const emp_tokens_t *tokens = emp_theme_tokens();
    size_t missing = 0;
    for (size_t offset = offsetof(emp_tokens_t, spacing); offset < offsetof(emp_tokens_t, font); offset += sizeof(float)) {
        float number = 0.0f;
        (void)memcpy(&number, (const unsigned char *)tokens + offset, sizeof(number));
        missing += number == 0.0f ? 1U : 0U;
    }
    for (size_t offset = 0; offset < sizeof(tokens->color); offset += sizeof(emp_color_t)) {
        emp_color_t color = {0};
        (void)memcpy(&color, (const unsigned char *)&tokens->color + offset, sizeof(color));
        missing += color.color == 0U ? 1U : 0U;
    }
    emp_check(missing == 0U, "the light theme sets each value");
}

static void check_copy(void)
{
    emp_theme_t theme = {.name = "temporary", .tokens = {.spacing = 6, .font.mono = "Test Mono"}};
    set_theme(&theme);
    theme = (emp_theme_t){0};
    lv_obj_t *widget = add_widget(emp_test_screen(), &panel);
    emp_check(lv_obj_get_style_pad_top(widget, LV_PART_MAIN) == 24 && emp_theme_tokens()->spacing == 6.0f &&
                  strcmp(emp_theme_tokens()->font.mono, "Test Mono") == 0,
              "the app can release its theme after the call");
    set_theme(&emp_theme_light);
}

int main(void)
{
    emp_check(emp_theme_tokens() == NULL, "no theme is active before the start");
    emp_check(emp_theme_set(&emp_theme_dark) == EMP_ERROR_NOT_STARTED, "a theme needs a running app");
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    emp_check(emp_theme_tokens() != NULL && emp_theme_tokens()->spacing == 4.0f, "the light theme is active first");
    check_light_theme();
    check_windows();
    lv_obj_clean(emp_test_screen());
    check_other_values();
    check_geometry();
    check_base_themes();
    check_copy();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_check(emp_theme_tokens() == NULL, "no theme is active after the stop");
    return emp_check_exit_code();
}
