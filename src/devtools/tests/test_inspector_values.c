/* The values in the inspector, and the style and the block that supplied each one. The expected sources come from
 * docs/styles.md, "Order" and "States". */

#include "inspector_view.h"

#include <empennage/devtools.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>

enum { WIDTH = 800, HEIGHT = 400 };

static const emp_style_t card = {
    .name = "card", .pad = 4, .bg = EMP_BLUE_500, .border = 2, .radius = EMP_RADIUS_MD, .hover = {.bg = EMP_BLUE_600},
};

/* Adds a widget at a fixed place. It has the styles of the LVGL theme. */
static lv_obj_t *add_themed(void)
{
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    lv_obj_set_pos(widget, 20, 20);
    lv_obj_set_size(widget, 200, 100);
    return widget;
}

static lv_obj_t *add_plain(void)
{
    lv_obj_t *widget = add_themed();
    lv_obj_remove_style_all(widget);
    lv_obj_set_pos(widget, 20, 20);
    lv_obj_set_size(widget, 200, 100);
    return widget;
}

static void apply(lv_obj_t *widget, const emp_style_t *style)
{
    emp_check(emp_style_apply(widget, style) == EMP_OK, "the widget accepts the style");
}

/* Opens the inspector and selects the widget at this place. */
static void inspect(float x, float y)
{
    emp_check(emp_test_run(0) == EMP_OK && emp_test_key(EMP_KEY_F12, 0) == EMP_OK &&
                  emp_test_mouse_move(x, y) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK && emp_test_run(0) == EMP_OK,
              "the user selects a widget");
}

/* Closes the inspector and removes all widgets. */
static void finish(void)
{
    emp_check(emp_test_key(EMP_KEY_F12, 0) == EMP_OK && emp_test_mouse_move(WIDTH - 1, HEIGHT - 1) == EMP_OK,
              "the user closes the inspector");
    lv_obj_clean(emp_test_screen());
}

static void check_line(const char *field, const char *value, const char *source, const char *description)
{
    emp_check(emp_test_run(0) == EMP_OK && view_has_line(emp_test_screen(), NULL, field, value, source), description);
}

static void check_styles(void)
{
    static const emp_style_t compact = {.name = "compact", .pad_l = 1, .bg = EMP_RED_500, .bg.opacity = 50};
    static const emp_style_t unnamed = {.margin = EMP_ZERO, .shadow = EMP_SHADOW_MD};
    lv_obj_t *widget = add_plain();
    apply(widget, &card);
    apply(widget, &compact);
    apply(widget, &unnamed);
    inspect(100, 60);
    emp_check(view_has(emp_test_screen(), "Styles of main: card, compact, (no name)"),
              "the panel has the styles in their order");
    check_line("pad_t", "4 steps, 16 px", "card, base", "a field for all sides supplies one side");
    check_line("pad_l", "1 step, 4 px", "compact, base", "a later style supplies one side");
    check_line("bg", "EMP_RED_500, #FB2C36, 50 %", "compact, base", "a later style replaces the color");
    check_line("border", "2 px", "card, base", "an earlier style supplies a field that no later style has");
    check_line("radius", "EMP_RADIUS_MD, 6 px", "card, base", "a token has its name and its value");
    check_line("margin_t", "0 steps, 0 px", "(no name), base", "a forced zero is a value");
    check_line("shadow", "EMP_SHADOW_MD, blur 6 px", "(no name), base", "a style can have no name");
    emp_check(!view_has_field(emp_test_screen(), "grow"), "a field that nothing sets has no line");
    finish();
}

static void check_blocks(void)
{
    static const emp_style_t wide = {
        .name = "wide", .bg = EMP_RED_500, .pad = 1, .md = {.pad = 2}, .lg = {.pad = 3}, .focus = {.pad = 5},
    };
    lv_obj_t *widget = add_plain();
    apply(widget, &card);
    apply(widget, &wide);
    emp_check(emp_test_mouse_move(100, 60) == EMP_OK, "the mouse is over the widget");
    inspect(100, 60);
    check_line("bg", "EMP_BLUE_600, #155DFC", "card, hover", "a hover block is stronger than a later base block");
    check_line("pad_t", "2 steps, 8 px", "wide, md", "the panel names the block of the window width");
    lv_obj_add_state(widget, LV_STATE_FOCUS_KEY);
    check_line("pad_t", "5 steps, 20 px", "wide, focus", "the panel follows the state");
    lv_obj_remove_state(widget, LV_STATE_FOCUS_KEY);
    emp_check(emp_test_resize(1100, HEIGHT) == EMP_OK, "the user makes the window wider");
    check_line("pad_t", "3 steps, 12 px", "wide, lg", "the panel follows the window width");
    emp_check(emp_test_resize(WIDTH, HEIGHT) == EMP_OK, "the window has its first size again");
    finish();
}

static void check_lvgl_theme(void)
{
    static const emp_style_t line = {.name = "line", .outline = 1, .pad = 4};
    lv_obj_t *widget = add_themed();
    apply(widget, &line);
    inspect(100, 60);
    check_line("pad_t", "4 steps, 16 px", "line, base", "a style is stronger than the LVGL theme");
    check_line("border", "2 px", "LVGL", "the LVGL theme supplies the fields that the style does not have");
    finish();

    lv_obj_t *button = lv_button_create(emp_test_screen());
    lv_obj_set_pos(button, 20, 20);
    lv_obj_set_size(button, 200, 100);
    apply(button, &line);
    inspect(100, 60);
    emp_check(view_has(emp_test_screen(), "lv_button"), "the user selected the button");
    check_line("outline", "1 px", "line, base", "without a state, the outline comes from the style");
    lv_obj_add_state(button, LV_STATE_FOCUS_KEY);
    check_line("outline", "3 px", "LVGL", "a state of the LVGL theme is stronger than a base block");
    finish();
}

static void check_local_styles(void)
{
    lv_obj_t *widget = add_plain();
    static const emp_style_t tall = {.name = "tall", .pad = 4, .pressed = {.border = 1}};
    apply(widget, &tall);
    lv_obj_set_style_pad_top(widget, 7, LV_PART_MAIN);
    lv_obj_set_style_pad_bottom(widget, 16, LV_PART_MAIN);
    lv_obj_set_style_pad_left(widget, 9, LV_STATE_CHECKED);
    inspect(100, 60);
    check_line("pad_t", "7 px", "local LVGL style", "a local style is stronger than a style");
    check_line("pad_b", "16 px", "local LVGL style", "this is also true if both have the same value");
    check_line("w", "200 px", "local LVGL style", "lv_obj_set_size is a local style");
    lv_obj_add_state(widget, LV_STATE_CHECKED);
    check_line("pad_l", "9 px", "local LVGL style", "a local style can have a state");
    lv_obj_add_state(widget, LV_STATE_PRESSED);
    check_line("pad_t", "4 steps, 16 px", "tall, base", "a local style is weaker than a style with an active state block");
    finish();
}

static void check_added_style(void)
{
    static lv_style_t added;
    lv_style_init(&added);
    lv_style_set_pad_top(&added, 16);
    lv_obj_t *widget = add_plain();
    apply(widget, &card);
    lv_obj_add_style(widget, &added, LV_PART_MAIN);
    inspect(100, 60);
    check_line("pad_t", "16 px", "LVGL", "a later LVGL style supplies its value, although the style has an equal value");
    check_line("pad_b", "4 steps, 16 px", "card, base", "the style supplies the other fields");
    finish();
    lv_style_reset(&added);
}

static void check_color_parts(void)
{
    lv_obj_t *widget = add_plain();
    apply(widget, &card);
    lv_obj_set_style_bg_color(widget, lv_color_hex(0x102030), LV_PART_MAIN);
    inspect(100, 60);
    check_line("bg", "#102030", "local LVGL style", "the color comes from the local style");
    check_line("bg_opa", "100 %", "card, base", "the opacity comes from a different source");
    lv_obj_set_style_bg_opa(widget, LV_OPA_50, LV_PART_MAIN);
    check_line("bg", "#102030, 50 %", "local LVGL style", "a color contains the opacity");
    emp_check(!view_has_field(emp_test_screen(), "bg_opa"), "an opacity from the same source has no line");
    finish();
}

static void check_gradient(void)
{
    static const emp_style_t bar = {
        .name = "bar", .bg = EMP_BLUE_500, .gradient = EMP_GRADIENT_TO_LEFT, .from = EMP_RED_500, .to = EMP_BLACK,
    };
    lv_obj_t *widget = add_plain();
    apply(widget, &bar);
    inspect(100, 60);
    check_line("gradient", "EMP_GRADIENT_TO_LEFT", "bar, base", "the panel has the direction");
    check_line("from", "EMP_RED_500, #FB2C36", "bar, base", "the first color is not changed by the direction");
    check_line("to", "EMP_BLACK, #000000", "bar, base", "the last color is not changed by the direction");
    emp_check(!view_has_field(emp_test_screen(), "bg"), "the gradient replaces the background");
    finish();
}

static void check_inherited_text(void)
{
    static const emp_style_t page = {.name = "page", .text_size = EMP_TEXT_SM, .text_color = EMP_GREEN_600};
    static const emp_style_t strong = {.name = "strong", .weight = EMP_WEIGHT_BOLD};
    lv_obj_t *parent = add_plain();
    apply(parent, &page);
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text_static(label, "Inherited text");
    apply(label, &strong);
    inspect(25, 25);
    emp_check(view_has(emp_test_screen(), "lv_label"), "the user selected the label");
    check_line("weight", "EMP_WEIGHT_BOLD, 700", "strong, base", "the label has its own weight");
    check_line("text_size", "EMP_TEXT_SM, 14 px", "page, base, inherited", "the size comes from the parent");
    check_line("leading", "EMP_TEXT_SM, 20 px", "page, base, inherited", "the text size supplies the line height");
    check_line("text_color", "EMP_GREEN_600, #00A63E", "page, base, inherited", "the color comes from the parent");
    lv_obj_set_style_text_color(parent, lv_color_hex(0x102030), LV_PART_MAIN);
    check_line("text_color", "#102030", "local LVGL style, inherited", "a local style of the parent is stronger");
    finish();
}

static void check_layout(void)
{
    static const emp_style_t grid = {.name = "grid", .flow = EMP_GRID, .cols = 2, .gap = 2, .gap_x = 1};
    static const emp_style_t cell = {.name = "cell", .col_start = 2, .w = EMP_FRACTION(1, 2), .h = 5};
    static const int32_t app_tracks[] = {40, LV_GRID_FR(2), LV_GRID_TEMPLATE_LAST};
    lv_obj_t *parent = add_plain();
    apply(parent, &grid);
    lv_obj_t *child = lv_obj_create(parent);
    lv_obj_remove_style_all(child);
    apply(child, &cell);
    inspect(30, 100);
    check_line("flow", "EMP_GRID", "grid, base", "the panel has the layout");
    check_line("cols", "1fr, 1fr", "grid, base", "the tracks of the grid come from the style");
    check_line("gap_x", "1 step, 4 px", "grid, base", "a gap for one direction replaces the gap");
    check_line("gap_y", "2 steps, 8 px", "grid, base", "the gap applies to the other direction");
    lv_obj_set_grid_dsc_array(parent, app_tracks, app_tracks);
    check_line("cols", "40 px, 2fr", "local LVGL style", "the app can replace the tracks");
    finish();

    parent = add_plain();
    apply(parent, &grid);
    child = lv_obj_create(parent);
    lv_obj_remove_style_all(child);
    apply(child, &cell);
    inspect(130, 30);
    check_line("col_start", "2", "cell, base", "the panel has the cell of a child");
    emp_check(!view_has_field(emp_test_screen(), "row_start"), "a cell that the grid found is not a style value");
    check_line("w", "EMP_FRACTION, 50 %", "cell, base", "a part of the parent is a percentage");
    lv_obj_set_grid_cell(child, LV_GRID_ALIGN_START, 0, 1, LV_GRID_ALIGN_START, 0, 1);
    check_line("col_start", "1", "local LVGL style", "the app can replace the cell");
    finish();
}

static void check_parts(void)
{
    static const emp_style_t knob = {.name = "round", .bg = EMP_WHITE, .opacity = 50};
    lv_obj_t *slider = lv_slider_create(emp_test_screen());
    lv_obj_set_pos(slider, 40, 40);
    lv_obj_set_size(slider, 200, 20);
    emp_check(emp_style_apply_part(slider, LV_PART_KNOB, &knob) == EMP_OK, "the knob accepts the style");
    inspect(140, 50);
    emp_check(view_has(emp_test_screen(), "Styles of main: none") && view_has(emp_test_screen(), "Styles of knob: round"),
              "the panel has the styles of each part");
    emp_check(view_has_line(emp_test_screen(), "knob", "bg", "EMP_WHITE, #FFFFFF", "round, base") &&
                  view_has_line(emp_test_screen(), "knob", "opacity", "50 %", "round, base"),
              "the panel has the values of the knob");
    emp_check(!view_has_line(emp_test_screen(), "knob", "text_color", "", ""), "a part shows no inherited values");
    finish();
}

static void check_scale_and_theme(void)
{
    static const emp_style_t action = {
        .name = "action", .bg = EMP_PRIMARY, .border_color = EMP_BLACK, .border_color.mix = 10, .pad = 4, .transition = EMP_TRANSITION_COLORS, .duration = 200,
    };
    static const emp_theme_t red = {.name = "red", .tokens = {.color = {.primary = EMP_RED_500}}};
    lv_obj_t *widget = add_plain();
    apply(widget, &action);
    inspect(100, 60);
    check_line("transition", "EMP_TRANSITION_COLORS", "action, base", "the panel has the transition");
    check_line("duration", "200 ms", "action, base", "the panel has the time of the transition");
    emp_check(emp_theme_set(&red) == EMP_OK, "the app sets a theme");
    check_line("bg", "EMP_PRIMARY, #FB2C36", "action, base", "the panel follows the theme");
    /* The foreground of the light theme is #09090B, and 10 % of it is #010101. */
    check_line("border_color", "EMP_BLACK, mix 10 %, #010101", "action, base", "the panel has the mix of a color");
    emp_check(emp_test_set_scale(1.5f) == EMP_OK && lv_obj_get_style_pad_top(widget, LV_PART_MAIN) == 24,
              "the scale changes");
    check_line("pad_t", "4 steps, 16 px", "action, base", "the values are in logical pixels");
    emp_check(emp_test_set_scale(1.0f) == EMP_OK && emp_theme_set(&emp_theme_light) == EMP_OK,
              "the scale and the theme are as before");
    finish();
}

static void check_transition(void)
{
    static const emp_style_t fade = {
        .name = "fade", .bg = EMP_BLACK, .text_color = EMP_BLACK, .radius = EMP_RADIUS_MD, .duration = 200,
        .transition = EMP_TRANSITION_COLORS, .ease = EMP_EASE_LINEAR,
        .hover = {.bg = EMP_RGB(0x6496C8), .text_color = EMP_RGB(0x6496C8)},
    };
    lv_obj_t *widget = add_plain();
    apply(widget, &fade);
    lv_obj_t *label = lv_label_create(widget);
    lv_label_set_text_static(label, "Inherited color");
    emp_check(emp_test_run(20) == EMP_OK && emp_test_mouse_move(100, 90) == EMP_OK, "the mouse is over the widget");
    inspect(100, 90);
    emp_check(emp_test_run(100) == EMP_OK, "one half of the transition is complete");
    check_line("bg", "#324B64", "fade, hover, changing", "the panel has the value on the screen");
    check_line("radius", "EMP_RADIUS_MD, 6 px", "fade, base", "the other values do not change");
    emp_check(emp_test_mouse_move(25, 25) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK,
              "the user selects the label");
    check_line("text_color", "#324B64", "fade, hover, inherited, changing", "a child has the value of its parent");
    emp_check(emp_test_run(100) == EMP_OK, "the transition is complete");
    check_line("text_color", "EMP_RGB, #6496C8", "fade, hover, inherited", "the panel has the end value");
    emp_check(lv_color_eq(lv_obj_get_style_bg_color(widget, LV_PART_MAIN), lv_color_hex(0x6496C8)),
              "the inspector does not stop the transition");
    finish();
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    emp_check(emp_inspector_start(0) == EMP_OK, "the inspector starts");
    check_styles();
    check_blocks();
    check_lvgl_theme();
    check_local_styles();
    check_added_style();
    check_color_parts();
    check_gradient();
    check_inherited_text();
    check_layout();
    check_parts();
    check_scale_and_theme();
    check_transition();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
