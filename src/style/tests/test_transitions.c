/* The values during a transition: start, middle and end. */

#include "transition_check.h"

#include <empennage/testkit.h>
#include <stddef.h>

static int32_t get(const lv_obj_t *widget, lv_style_prop_t property)
{
    return lv_obj_get_style_prop(widget, LV_PART_MAIN, property).num;
}

/* --- Time --- */

static void check_colors(void)
{
    static const emp_style_t style = {
        .bg = EMP_RGB(0x000000), .transition = EMP_TRANSITION_COLORS, .duration = 200, .ease = EMP_EASE_LINEAR,
        .hover = {.bg = EMP_RGB(0x6496C8)},
    };
    lv_obj_t *widget = add_widget(&style);
    const uint32_t frames = emp_test_frame_count();
    point_at_widget(true);
    emp_check(background(widget) == 0x000000U, "a transition starts with the old color");
    run(100);
    emp_check(background(widget) == 0x324B64U, "in the middle, the color is between the two colors");
    run(90);
    emp_check(background(widget) == 0x5F8FBEU, "before the end, the color is not complete");
    run(10);
    emp_check(background(widget) == 0x6496C8U, "a transition ends with the new color");
    emp_check(emp_test_frame_count() == frames + 20U, "each step of the transition is on the screen");
    check_idle();
    point_at_widget(false);
    run(100);
    emp_check(background(widget) == 0x324B64U, "the way back is also smooth");
    run(100);
    emp_check(background(widget) == 0x000000U, "the old color comes back");
    check_idle();
    lv_obj_clean(emp_test_screen());
}

/* The expected numbers are 200 times the curves of Tailwind at 20, 40, 60 and 80 percent of the time. A separate
 * program with exact decimal numbers calculated them. */
static void check_ease(emp_ease_t ease, float duration, uint32_t step, const int32_t expected[4])
{
    const emp_style_t style = {
        .bg = EMP_RGB(0x000000), .transition = EMP_TRANSITION_COLORS, .duration = duration, .ease = ease,
        .hover = {.bg = EMP_RGB(0xC80000)},
    };
    lv_obj_t *widget = add_widget(&style);
    point_at_widget(true);
    for (size_t i = 0; i < 4; i++) {
        run(step);
        emp_check(is_near((int32_t)(background(widget) >> 16U), expected[i]), "the color follows the curve of Tailwind");
    }
    emp_check(background(widget) != 0xC80000U, "the transition is not complete");
    run(step);
    emp_check(background(widget) == 0xC80000U, "the transition is complete after its duration");
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

static void check_curves(void)
{
    static const int32_t linear[] = {40, 80, 120, 160};
    static const int32_t ease_in[] = {13, 45, 88, 140};
    static const int32_t ease_out[] = {100, 151, 180, 196};
    static const int32_t ease_in_out[] = {27, 123, 175, 195};
    check_ease(EMP_EASE_LINEAR, 100, 20, linear);
    check_ease(EMP_EASE_IN, 500, 100, ease_in);
    check_ease(EMP_EASE_OUT, 1000, 200, ease_out);
    check_ease(EMP_EASE_IN_OUT, 300, 60, ease_in_out);
    check_ease(EMP_EASE_UNSET, 0, 30, ease_in_out); /* The defaults of Tailwind: 150 ms and ease-in-out. */
}

static void check_delay(void)
{
    static const emp_style_t style = {
        .bg = EMP_RGB(0x000000), .transition = EMP_TRANSITION_COLORS, .duration = 100, .delay = 60,
        .ease = EMP_EASE_LINEAR, .hover = {.bg = EMP_RGB(0xC80000)},
    };
    lv_obj_t *widget = add_widget(&style);
    point_at_widget(true);
    const uint32_t frames = emp_test_frame_count();
    run(60);
    emp_check(background(widget) == 0U && emp_test_frame_count() <= frames + 1U, "nothing changes during the delay");
    run(50);
    emp_check(background(widget) == 0x640000U, "the change starts after the delay");
    run(50);
    emp_check(background(widget) == 0xC80000U, "the delay is not a part of the duration");
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

/* As in CSS, the block that becomes active supplies the time. */
static void check_block_time(void)
{
    static const emp_style_t style = {
        .bg = EMP_RGB(0x000000), .transition = EMP_TRANSITION_COLORS, .duration = 400, .ease = EMP_EASE_LINEAR,
        .hover = {.bg = EMP_RGB(0xC80000), .duration = 100},
    };
    lv_obj_t *widget = add_widget(&style);
    point_at_widget(true);
    run(50);
    emp_check(background(widget) == 0x640000U, "the hover block supplies the time of the change to hover");
    run(50);
    point_at_widget(false);
    run(100);
    emp_check(background(widget) == 0x960000U, "the base block supplies the time of the change back");
    lv_obj_clean(emp_test_screen());
}

/* --- Values --- */

static void check_opacity(void)
{
    static const emp_style_t style = {
        .bg = EMP_RGB(0x000000), .transition = EMP_TRANSITION_OPACITY, .duration = 100, .ease = EMP_EASE_LINEAR,
        .hover = {.bg = EMP_RGB(0xC80000), .opacity = 20},
    };
    lv_obj_t *widget = add_widget(&style);
    point_at_widget(true);
    emp_check(get(widget, LV_STYLE_OPA_LAYERED) == 255, "a widget without an opacity starts with 100 percent");
    emp_check(background(widget) == 0xC80000U, "a transition of the opacity does not include the colors");
    run(50);
    emp_check(get(widget, LV_STYLE_OPA_LAYERED) == 153, "in the middle, the opacity is 60 percent");
    run(50);
    emp_check(get(widget, LV_STYLE_OPA_LAYERED) == 51, "at the end, the opacity is 20 percent");
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

/* A background that appears has its color from the start. In LVGL, the color of no background is white, and a dark
 * theme would show a flash. */
static void check_transparent(void)
{
    static const emp_style_t style = {
        .transition = EMP_TRANSITION_COLORS, .duration = 100, .ease = EMP_EASE_LINEAR,
        .hover = {.bg = EMP_RGB(0x27272A)}, .pressed = {.bg = EMP_TRANSPARENT},
    };
    lv_obj_t *widget = add_widget(&style);
    point_at_widget(true);
    emp_check(get(widget, LV_STYLE_BG_OPA) == 0, "the background starts transparent");
    run(50);
    emp_check(background(widget) == 0x27272AU && is_near(get(widget, LV_STYLE_BG_OPA), 128),
              "a background that appears changes only its opacity");
    run(50);
    point_at_widget(false);
    run(50);
    emp_check(background(widget) == 0x27272AU && is_near(get(widget, LV_STYLE_BG_OPA), 128),
              "a background that disappears keeps its color");
    run(50);
    emp_check(get(widget, LV_STYLE_BG_OPA) == 0, "the background is transparent again");
    point_at_widget(true);
    run(100);
    emp_check(emp_test_mouse_button(true) == EMP_OK, "the user presses the button");
    run(50);
    emp_check(background(widget) == 0x27272AU, "EMP_TRANSPARENT has the same rule");
    emp_check(emp_test_mouse_button(false) == EMP_OK, "the user releases the button");
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

static void check_shadow_and_lines(void)
{
    static const emp_style_t style = {
        .transition = EMP_TRANSITION_ALL, .duration = 100, .ease = EMP_EASE_LINEAR,
        .hover = {.shadow = EMP_SHADOW_MD, .border = 4, .border_color = EMP_RGB(0xC80000), .radius = EMP_RADIUS_FULL},
    };
    lv_obj_t *widget = add_widget(&style);
    point_at_widget(true);
    emp_check(get(widget, LV_STYLE_SHADOW_WIDTH) == 0 && get(widget, LV_STYLE_SHADOW_OPA) == 0,
              "a shadow that appears starts without a width and an opacity");
    run(50);
    emp_check(get(widget, LV_STYLE_SHADOW_WIDTH) == 6 && is_near(get(widget, LV_STYLE_SHADOW_OPA), 13),
              "in the middle, a shadow has one half of its width and its opacity");
    emp_check(get(widget, LV_STYLE_BORDER_WIDTH) == 2 &&
                  (lv_color_to_u32(lv_obj_get_style_border_color(widget, LV_PART_MAIN)) & 0xFFFFFFU) == 0xC80000U,
              "a border that appears becomes wider and has its color from the start");
    emp_check(is_near(get(widget, LV_STYLE_RADIUS), 10), "a full radius counts as one half of the height");
    run(50);
    emp_check(get(widget, LV_STYLE_SHADOW_WIDTH) == 12 && get(widget, LV_STYLE_SHADOW_OPA) == 26,
              "at the end, the shadow is complete");
    emp_check(get(widget, LV_STYLE_RADIUS) == LV_RADIUS_CIRCLE, "at the end, the radius is full");
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

static void check_gradient(void)
{
    static const emp_style_t style = {
        .gradient = EMP_GRADIENT_TO_RIGHT, .from = EMP_RGB(0x000000), .to = EMP_RGB(0xC80000),
        .transition = EMP_TRANSITION_COLORS, .duration = 100, .ease = EMP_EASE_LINEAR,
        .hover = {.from = EMP_RGB(0x0000C8)}, .pressed = {.gradient = EMP_GRADIENT_NONE, .bg = EMP_RGB(0x00C800)},
    };
    lv_obj_t *widget = add_widget(&style);
    point_at_widget(true);
    run(50);
    emp_check(background(widget) == 0x000064U, "the colors of a gradient change smoothly");
    run(50);
    emp_check(emp_test_mouse_button(true) == EMP_OK && background(widget) == 0x00C800U,
              "a gradient changes immediately into a plain background");
    emp_check(emp_test_mouse_button(false) == EMP_OK, "the user releases the button");
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

/* The label has no color of its own, thus it shows the color of the widget at each moment. */
static void check_text_color(void)
{
    static const emp_style_t page = {.text_color = EMP_RGB(0x000000)};
    static const emp_style_t style = {.transition = EMP_TRANSITION_COLORS, .duration = 100, .ease = EMP_EASE_LINEAR,
                                      .hover = {.text_color = EMP_RGB(0xC80000)}};
    emp_check(emp_style_apply(emp_test_screen(), &page) == EMP_OK, "the screen accepts the style");
    lv_obj_t *widget = add_widget(&style);
    lv_obj_t *label = lv_label_create(widget);
    lv_label_set_text_static(label, "Save");
    run(20);
    point_at_widget(true);
    run(50);
    emp_check((lv_color_to_u32(lv_obj_get_style_text_color(label, LV_PART_MAIN)) & 0xFFFFFFU) == 0x640000U,
              "the text changes smoothly from the inherited color");
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
    emp_check(emp_style_remove(emp_test_screen(), &page) == EMP_OK, "the screen loses the style");
}

/* A value of an LVGL style, for example of the LVGL theme, is also a start and an end. */
static void check_foreign_values(void)
{
    static const emp_style_t style = {.transition = EMP_TRANSITION_COLORS, .duration = 100, .ease = EMP_EASE_LINEAR,
                                      .hover = {.bg = EMP_RGB(0xC80000)}};
    lv_obj_t *widget = add_widget(&style);
    static lv_style_t foreign;
    lv_style_init(&foreign);
    lv_style_set_bg_color(&foreign, lv_color_hex(0x0000C8));
    lv_style_set_bg_opa(&foreign, LV_OPA_COVER);
    lv_obj_add_style(widget, &foreign, LV_PART_MAIN);
    run(20);
    point_at_widget(true);
    emp_check(background(widget) == 0x0000C8U, "the change starts with the color of LVGL");
    run(50);
    emp_check(background(widget) == 0x640064U, "in the middle, the color of LVGL is one half");
    run(50);
    point_at_widget(false);
    run(50);
    emp_check(background(widget) == 0x640064U, "the way back goes to the color of LVGL");
    lv_obj_clean(emp_test_screen());
    lv_style_reset(&foreign);
}

static void check_part(void)
{
    static const emp_style_t knob = {.bg = EMP_RGB(0x000000), .transition = EMP_TRANSITION_COLORS, .duration = 100,
                                     .ease = EMP_EASE_LINEAR, .hover = {.bg = EMP_RGB(0xC80000)}};
    static const emp_style_t track = {.bg = EMP_RGB(0x000000), .hover = {.bg = EMP_RGB(0xC80000)}};
    lv_obj_t *slider = lv_slider_create(emp_test_screen());
    lv_obj_remove_style_all(slider);
    lv_obj_set_pos(slider, 40, 40);
    lv_obj_set_size(slider, 100, 40);
    emp_check(emp_style_apply_part(slider, LV_PART_KNOB, &knob) == EMP_OK && emp_style_apply(slider, &track) == EMP_OK,
              "the parts accept their styles");
    run(20);
    point_at_widget(true);
    run(50);
    emp_check((lv_color_to_u32(lv_obj_get_style_bg_color(slider, LV_PART_KNOB)) & 0xFFFFFFU) == 0x640000U,
              "a part has its own transition");
    emp_check(background(slider) == 0xC80000U, "a part without a transition changes immediately");
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

/* --- Size and position --- */

static void check_size(void)
{
    static const emp_style_t style = {
        .w = 20, .h = 10, .left = 10, .top = 10, .transition = EMP_TRANSITION_ALL, .duration = 100,
        .ease = EMP_EASE_LINEAR,
        .hover = {.w = 30, .h = 20, .left = 5, .top = 6, .translate_x = 2, .translate_y = -4},
    };
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(widget);
    emp_check(emp_style_apply(widget, &style) == EMP_OK, "the widget accepts the style");
    run(20);
    point_at_widget(true);
    run(0);
    emp_check(lv_obj_get_width(widget) == 80 && lv_obj_get_x(widget) == 40, "the change starts with the old size");
    run(50);
    emp_check(lv_obj_get_width(widget) == 100 && lv_obj_get_height(widget) == 60, "the size changes smoothly");
    emp_check(lv_obj_get_x(widget) == 34 && lv_obj_get_y(widget) == 24, "the position changes smoothly");
    run(50);
    emp_check(lv_obj_get_width(widget) == 120 && lv_obj_get_height(widget) == 80 && lv_obj_get_x(widget) == 28 &&
                  lv_obj_get_y(widget) == 8,
              "the size and the position are complete");
    point_at_widget(false);
    lv_obj_clean(emp_test_screen());
}

/* The parent has 200 pixels inside. */
static void check_percent(void)
{
    static const emp_style_t parent_style = {.w = 54, .h = 20, .pad = 2};
    static const emp_style_t style = {
        .w = EMP_FRACTION(1, 2), .h = 10, .transition = EMP_TRANSITION_ALL, .duration = 200, .ease = EMP_EASE_LINEAR,
        .hover = {.w = EMP_FULL}, .pressed = {.w = 5}, .disabled = {.w = EMP_FIT},
    };
    lv_obj_t *parent = add_widget(&parent_style);
    use_style_size(parent);
    lv_obj_t *widget = lv_obj_create(parent);
    lv_obj_remove_style_all(widget);
    emp_check(emp_style_apply(widget, &style) == EMP_OK, "the widget accepts the style");
    run(20);
    emp_check(lv_obj_get_width(widget) == 100, "the widget has one half of the parent");
    lv_obj_add_state(widget, LV_STATE_HOVERED);
    run(10);
    emp_check(lv_obj_get_width(widget) == 105, "a width in percent changes in steps of one pixel");
    run(90);
    emp_check(lv_obj_get_width(widget) == 150, "in the middle, the width is 75 percent");
    run(100);
    emp_check(lv_obj_get_width(widget) == 200, "at the end, the width is 100 percent");
    lv_obj_add_state(widget, LV_STATE_PRESSED);
    run(100);
    emp_check(lv_obj_get_width(widget) == 110, "a percentage changes smoothly into pixels");
    run(100);
    emp_check(lv_obj_get_width(widget) == 20, "at the end, the width is in pixels");
    lv_obj_add_state(widget, LV_STATE_DISABLED);
    run(0);
    emp_check(lv_obj_get_width(widget) == 0, "as in CSS, a change to the size of the content is immediate");
    lv_obj_clean(emp_test_screen());
}

/* The padding makes the widget larger, and the margin moves it. */
static void check_space(void)
{
    static const emp_style_t row_style = {.flow = EMP_ROW, .w = 60, .h = 20};
    static const emp_style_t style = {
        .w = EMP_FIT, .h = EMP_FIT, .pad = 2, .transition = EMP_TRANSITION_ALL, .duration = 100, .ease = EMP_EASE_LINEAR,
        .hover = {.pad = 4, .margin_l = 5},
    };
    lv_obj_t *row = add_widget(&row_style);
    lv_obj_t *widget = lv_obj_create(row);
    lv_obj_remove_style_all(widget);
    emp_check(emp_style_apply(widget, &style) == EMP_OK, "the widget accepts the style");
    run(20);
    lv_obj_add_state(widget, LV_STATE_HOVERED);
    run(50);
    emp_check(lv_obj_get_width(widget) == 24 && lv_obj_get_x(widget) == 10, "the space changes smoothly");
    run(50);
    emp_check(lv_obj_get_width(widget) == 32 && lv_obj_get_x(widget) == 20, "the space is complete");
    lv_obj_clean(emp_test_screen());
}

/* A grid places its children after each layout. This must end in each frame, also if a child changes its size. */
static void check_grid(void)
{
    static const emp_style_t grid_style = {.flow = EMP_GRID, .cols = 2, .row_tracks = {EMP_FIT, EMP_FIT}, .w = 50,
                                           .h = EMP_FIT, .gap = 1,
                                           .transition = EMP_TRANSITION_ALL, .duration = 100, .ease = EMP_EASE_LINEAR,
                                           .disabled = {.w = 60, .gap = 3}};
    static const emp_style_t cell = {.w = 10, .h = 5, .transition = EMP_TRANSITION_ALL, .duration = 100,
                                     .ease = EMP_EASE_LINEAR, .hover = {.h = 15}};
    lv_obj_t *grid = add_widget(&grid_style);
    use_style_size(grid);
    lv_obj_t *children[3];
    for (size_t i = 0; i < 3; i++) {
        children[i] = lv_obj_create(grid);
        lv_obj_remove_style_all(children[i]);
        emp_check(emp_style_apply(children[i], &cell) == EMP_OK, "the child accepts the style");
    }
    run(50);
    emp_check(lv_obj_get_y(children[2]) == 24, "the third child is in the second row");
    lv_obj_add_state(children[0], LV_STATE_HOVERED);
    lv_obj_set_disabled(grid, true);
    const uint32_t frames = emp_test_frame_count();
    run(50);
    emp_check(emp_test_frame_count() == frames + 5U, "each step of a grid is one frame");
    emp_check(lv_obj_get_y(children[2]) == 48 && lv_obj_get_x(children[1]) == 114,
              "the other children follow the size and the gap");
    run(50);
    emp_check(lv_obj_get_y(children[2]) == 72 && lv_obj_get_width(grid) == 240, "the grid is complete");
    check_idle();
    lv_obj_clean(emp_test_screen());
}

int main(void)
{
    start_app(false);
    check_colors();
    check_curves();
    check_delay();
    check_block_time();
    check_opacity();
    check_transparent();
    check_shadow_and_lines();
    check_gradient();
    check_text_color();
    check_foreign_values();
    check_part();
    check_size();
    check_percent();
    check_space();
    check_grid();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
