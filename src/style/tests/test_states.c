/* The blocks hover, focus, pressed and disabled: input selects them, and their order is the order of the spec. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

enum { WIDTH = 320, HEIGHT = 240 };

static lv_obj_t *add_widget(const emp_style_t *style)
{
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(widget);
    lv_obj_set_pos(widget, 40, 40);
    lv_obj_set_size(widget, 100, 40);
    emp_check(emp_style_apply(widget, style) == EMP_OK, "the widget accepts the style");
    return widget;
}

static uint32_t background(const lv_obj_t *widget)
{
    return lv_color_to_u32(lv_obj_get_style_bg_color(widget, LV_PART_MAIN)) & 0xFFFFFFU;
}

static int32_t pad_top(const lv_obj_t *widget)
{
    return lv_obj_get_style_pad_top(widget, LV_PART_MAIN);
}

/* --- Input --- */

/* Returns the group that receives the keys of the window. */
static lv_group_t *keyboard_group(void)
{
    for (lv_indev_t *device = lv_indev_get_next(NULL); device != NULL; device = lv_indev_get_next(device)) {
        if (lv_indev_get_type(device) == LV_INDEV_TYPE_KEYPAD) {
            return lv_indev_get_group(device);
        }
    }
    return NULL;
}

static const emp_style_t colors = {
    .bg = EMP_RGB(0x000001),
    .hover = {.bg = EMP_RGB(0x000002)},
    .focus = {.bg = EMP_RGB(0x000003)},
    .pressed = {.bg = EMP_RGB(0x000004)},
    .disabled = {.bg = EMP_RGB(0x000005)},
};

static void check_mouse(void)
{
    lv_obj_t *widget = add_widget(&colors);
    lv_group_add_obj(keyboard_group(), widget);
    emp_check(background(widget) == 1U, "a widget without a state uses the base block");
    emp_check(emp_test_mouse_move(60, 60) == EMP_OK && background(widget) == 2U, "the mouse selects the hover block");
    emp_check(emp_test_mouse_button(true) == EMP_OK && background(widget) == 4U, "the button selects the pressed block");
    emp_check(emp_test_mouse_button(false) == EMP_OK, "the user releases the button");
    emp_check(lv_obj_has_state(widget, LV_STATE_FOCUSED) && background(widget) == 2U,
              "a click gives the focus, but it does not select the focus block");
    emp_check(emp_test_mouse_move(300, 200) == EMP_OK && background(widget) == 1U,
              "the base block comes back when the mouse leaves the widget");
    lv_obj_clean(emp_test_screen());
}

static void check_keyboard(void)
{
    lv_obj_t *first = add_widget(&colors);
    lv_obj_t *second = add_widget(&colors);
    lv_group_add_obj(keyboard_group(), first);
    lv_group_add_obj(keyboard_group(), second);
    emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && emp_test_key(LV_KEY_NEXT, 0) == EMP_OK,
              "the user presses Tab two times");
    emp_check(background(first) == 1U && background(second) == 3U, "the keyboard selects the focus block");
    emp_check(emp_test_mouse_move(60, 60) == EMP_OK && lv_obj_has_state(second, LV_STATE_HOVERED) &&
                  background(second) == 3U,
              "the focus block is stronger than the hover block");
    emp_check(emp_test_mouse_button(true) == EMP_OK && background(second) == 4U,
              "the pressed block is stronger than the focus block");
    lv_obj_add_state(second, LV_STATE_DISABLED);
    emp_check(background(second) == 5U, "the disabled block is the strongest one");
    emp_check(emp_test_mouse_button(false) == EMP_OK && emp_test_mouse_move(300, 200) == EMP_OK,
              "the user moves the mouse away");
    lv_obj_remove_state(second, LV_STATE_DISABLED);
    lv_obj_clean(emp_test_screen());
}

static void check_touch(void)
{
    lv_obj_t *widget = add_widget(&colors);
    emp_check(emp_test_touch(1, true, 60, 60) == EMP_OK && background(widget) == 4U, "a finger selects the pressed block");
    emp_check(emp_test_touch(1, false, 60, 60) == EMP_OK && background(widget) == 1U,
              "the base block comes back when the finger leaves the screen");
    lv_obj_clean(emp_test_screen());
}

/* --- Order --- */

enum { STATE_COUNT = 4, COMBINATION_COUNT = 16 };

/* From the weakest state to the strongest one. LVGL has a different order: its focus is weaker than its hover. */
static const lv_state_t order[STATE_COUNT] = {
    LV_STATE_HOVERED,
    LV_STATE_FOCUS_KEY,
    LV_STATE_PRESSED,
    LV_STATE_DISABLED,
};

/* Bit 0 is for hover, bit 1 for focus, bit 2 for pressed and bit 3 for disabled. */
static lv_state_t states_of(unsigned int bits)
{
    unsigned int states = 0;
    for (unsigned int i = 0; i < STATE_COUNT; i++) {
        states |= (bits & (1U << i)) != 0U ? (unsigned int)order[i] : 0U;
    }
    return (lv_state_t)states;
}

/* Makes a style that has only these state blocks. */
static emp_style_t style_with(unsigned int bits)
{
    emp_style_t style = {.bg = EMP_RGB(0x000001)};
    emp_style_values_t *const blocks[STATE_COUNT] = {&style.hover, &style.focus, &style.pressed, &style.disabled};
    const emp_style_values_t *const values[STATE_COUNT] = {&colors.hover, &colors.focus, &colors.pressed,
                                                           &colors.disabled};
    for (unsigned int i = 0; i < STATE_COUNT; i++) {
        if ((bits & (1U << i)) != 0U) {
            *blocks[i] = *values[i];
        }
    }
    return style;
}

/* The color for the strongest state in bits. */
static uint32_t strongest_color(unsigned int bits)
{
    static const uint32_t expected[COMBINATION_COUNT] = {1, 2, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 5};
    return expected[bits];
}

/* Each combination of blocks in a style, in each combination of states. This includes each pair of states. */
static void check_combinations(void)
{
    for (unsigned int blocks = 0; blocks < COMBINATION_COUNT; blocks++) {
        const emp_style_t style = style_with(blocks);
        lv_obj_t *widget = add_widget(&style);
        for (unsigned int states = 0; states < COMBINATION_COUNT; states++) {
            lv_obj_set_state(widget, states_of(states), true);
            char description[80];
            (void)lv_snprintf(description, sizeof(description), "blocks %u and states %u give the strongest color", blocks,
                              states);
            emp_check(background(widget) == strongest_color(blocks & states), description);
            lv_obj_set_state(widget, states_of(states), false);
        }
        lv_obj_delete(widget);
    }
}

/* A later block replaces only the fields that it sets. */
static void check_joined_states(void)
{
    static const emp_style_t style = {
        .pad = 1, .pad_l = 8, .border = 1, .text_size = EMP_TEXT_4XL,
        .hover = {.border = 2, .pad_x = 3},
        .focus = {.outline = 2},
        .pressed = {.pad = 2, .tracking = EMP_TRACKING_WIDE},
        .disabled = {.border = EMP_ZERO},
    };
    lv_obj_t *widget = add_widget(&style);
    lv_obj_set_state(widget, states_of(3), true);
    emp_check(lv_obj_get_style_border_width(widget, LV_PART_MAIN) == 2 &&
                  lv_obj_get_style_outline_width(widget, LV_PART_MAIN) == 2 && pad_top(widget) == 4,
              "hover and focus together give the values of the two blocks and of the base block");
    emp_check(lv_obj_get_style_pad_left(widget, LV_PART_MAIN) == 12,
              "the padding for two sides in a state replaces the base padding for one side");
    lv_obj_set_state(widget, states_of(7), true);
    emp_check(lv_obj_get_style_pad_left(widget, LV_PART_MAIN) == 8 && pad_top(widget) == 8,
              "the padding for all sides in a stronger state replaces the padding of the hover block");
    emp_check(lv_obj_get_style_text_letter_space(widget, LV_PART_MAIN) == 1,
              "the letter space of a state uses the text size of the base block");
    lv_obj_set_state(widget, states_of(15), true);
    emp_check(lv_obj_get_style_border_width(widget, LV_PART_MAIN) == 0 && pad_top(widget) == 8,
              "a state can force zero, and the other values stay");
    lv_obj_delete(widget);
}

/* The order of the blocks comes before the order of the styles. */
static void check_two_styles(void)
{
    static const emp_style_t first = {.bg = EMP_RGB(0x000001), .hover = {.bg = EMP_RGB(0x000002)},
                                      .pressed = {.bg = EMP_RGB(0x000004)}};
    static const emp_style_t second = {.bg = EMP_RGB(0x000011), .focus = {.bg = EMP_RGB(0x000013)},
                                       .pressed = {.bg = EMP_RGB(0x000014)}};
    lv_obj_t *widget = add_widget(&first);
    emp_check(emp_style_apply(widget, &second) == EMP_OK, "the widget accepts a second style");
    emp_check(background(widget) == 0x11U, "the base block of the later style is stronger");
    lv_obj_add_state(widget, LV_STATE_HOVERED);
    emp_check(background(widget) == 2U, "the hover block of an earlier style is stronger than a later base block");
    lv_obj_add_state(widget, LV_STATE_FOCUS_KEY);
    emp_check(background(widget) == 0x13U, "the focus block of the later style is stronger than the hover block");
    lv_obj_add_state(widget, LV_STATE_PRESSED);
    emp_check(background(widget) == 0x14U, "in the same block, the later style is stronger");
    emp_check(emp_style_remove(widget, &second) == EMP_OK && background(widget) == 4U,
              "the blocks of the earlier style stay after a removal");
    lv_obj_delete(widget);
}

/* The LVGL theme shows an outline for the keyboard focus. */
static void check_lvgl_theme(void)
{
    static const emp_style_t no_outline = {.outline = EMP_ZERO, .focus = {.outline = EMP_ZERO}};
    lv_obj_t *button = lv_button_create(emp_test_screen());
    lv_obj_add_state(button, LV_STATE_FOCUS_KEY);
    emp_check(lv_obj_get_style_outline_width(button, LV_PART_MAIN) > 0, "the LVGL theme shows the focus");
    emp_check(emp_style_apply(button, &no_outline) == EMP_OK && lv_obj_get_style_outline_width(button, LV_PART_MAIN) == 0,
              "the focus block replaces the value of the LVGL theme, also if it is equal to the base block");
    lv_obj_delete(button);
}

static void check_part(void)
{
    static const emp_style_t knob = {.bg = EMP_RGB(0x000001), .pressed = {.bg = EMP_RGB(0x000004)}};
    lv_obj_t *slider = lv_slider_create(emp_test_screen());
    lv_obj_remove_style_all(slider);
    emp_check(emp_style_apply_part(slider, LV_PART_KNOB, &knob) == EMP_OK, "the knob accepts a style");
    lv_obj_add_state(slider, LV_STATE_PRESSED);
    emp_check((lv_color_to_u32(lv_obj_get_style_bg_color(slider, LV_PART_KNOB)) & 0xFFFFFFU) == 4U,
              "a part follows the states of its widget");
    lv_obj_delete(slider);
}

/* --- Geometry and memory --- */

static void check_geometry(void)
{
    static const emp_style_t box = {.pad = 2, .hover = {.pad = 6}};
    lv_obj_t *widget = add_widget(&box);
    lv_obj_set_size(widget, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_t *child = lv_obj_create(widget);
    lv_obj_remove_style_all(child);
    lv_obj_set_size(child, 50, 20);
    lv_obj_set_clickable(child, false); /* As a label. LVGL gives the hover state only to the top clickable widget. */
    emp_check(emp_test_run(20) == EMP_OK && lv_obj_get_width(widget) == 66, "the base padding is around the child");
    emp_check(emp_test_mouse_move(50, 50) == EMP_OK && emp_test_run(20) == EMP_OK, "the user moves the mouse");
    emp_check(lv_obj_get_width(widget) == 98 && lv_obj_get_height(widget) == 68, "the hover padding changes the size");
    emp_check(emp_test_mouse_move(300, 200) == EMP_OK && emp_test_run(20) == EMP_OK && lv_obj_get_width(widget) == 66,
              "the size changes back");
    lv_obj_clean(emp_test_screen());
}

/* LVGL calculates the layout again only for some properties. A margin and the text fields are not among them if the
 * widget also has a shadow or an outline. */
/* LVGL cuts a widget at this distance from its edges. */
static void read_draw_size(lv_event_t *event)
{
    const int32_t *size = lv_event_get_param(event);
    int32_t *last = lv_event_get_user_data(event);
    *last = *size;
}

/* LVGL does not refresh a widget that it did not draw yet, if the state also changes the layout or the colors. */
static void check_before_first_frame(void)
{
    static const emp_style_t styles[] = {
        {.w = 10, .h = 10, .focus = {.outline = 2, .outline_offset = 2}},
        {.w = 10, .h = 10, .pad = 1, .focus = {.pad = 2, .outline = 2, .outline_offset = 2}},
        {.w = 10, .h = 10, .bg = EMP_RED_500, .focus = {.bg = EMP_BLUE_500, .outline = 2, .outline_offset = 2}},
    };
    for (size_t i = 0; i < sizeof(styles) / sizeof(styles[0]); i++) {
        int32_t draw_size = 0;
        lv_obj_t *widget = add_widget(&styles[i]);
        (void)lv_obj_add_event_cb(widget, read_draw_size, LV_EVENT_REFR_EXT_DRAW_SIZE, &draw_size);
        lv_group_add_obj(keyboard_group(), widget);
        emp_check(emp_test_key(LV_KEY_NEXT, 0) == EMP_OK && lv_obj_has_state(widget, LV_STATE_FOCUS_KEY),
                  "a new widget gets the focus");
        emp_check(draw_size == 4, "the outline of a new widget is not cut");
        lv_obj_delete(widget);
    }
    static const emp_style_t wide = {.w = EMP_FIT, .h = 10, .disabled = {.pad_x = 5}};
    lv_obj_t *widget = add_widget(&wide);
    lv_obj_set_width(widget, LV_SIZE_CONTENT);
    lv_obj_update_layout(widget);
    lv_obj_add_state(widget, LV_STATE_DISABLED);
    lv_obj_update_layout(widget);
    emp_check(lv_obj_get_width(widget) == 40, "the state of a new widget changes its layout");
    lv_obj_delete(widget);
}

static void check_margin_with_shadow(void)
{
    static const emp_style_t box = {.shadow = EMP_SHADOW_MD, .hover = {.margin_l = 5}};
    static const emp_style_t plain = {.bg = EMP_ZINC_100};
    lv_obj_t *row = add_widget(&plain);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_t *widget = lv_obj_create(row);
    lv_obj_remove_style_all(widget);
    lv_obj_set_size(widget, 30, 30);
    emp_check(emp_style_apply(widget, &box) == EMP_OK && emp_test_run(20) == EMP_OK, "the app draws the widget");
    const int32_t x = lv_obj_get_x(widget);
    emp_check(emp_test_mouse_move(50, 50) == EMP_OK && emp_test_run(20) == EMP_OK, "the user moves the mouse");
    emp_check(lv_obj_get_x(widget) == x + 20, "the hover margin moves a widget with a shadow");
    emp_check(emp_test_mouse_move(300, 200) == EMP_OK && emp_test_run(20) == EMP_OK && lv_obj_get_x(widget) == x,
              "the widget moves back");
    lv_obj_clean(emp_test_screen());
}

static void check_text_with_shadow(const emp_style_t *style, const char *description)
{
    lv_obj_t *widget = add_widget(style);
    lv_obj_t *label = lv_label_create(widget);
    lv_label_set_text_static(label, "Save the changes");
    emp_check(emp_test_run(20) == EMP_OK, "the app draws the text");
    const int32_t width = lv_obj_get_width(label);
    emp_check(emp_test_mouse_move(60, 60) == EMP_OK && emp_test_run(20) == EMP_OK, "the user moves the mouse");
    emp_check(lv_obj_get_width(label) > width, description);
    emp_check(emp_test_mouse_move(300, 200) == EMP_OK && emp_test_run(20) == EMP_OK && lv_obj_get_width(label) == width,
              "the text gets its old width");
    lv_obj_clean(emp_test_screen());
}

static void count_event(lv_event_t *event)
{
    int *count = lv_event_get_user_data(event);
    (*count)++;
}

/* LVGL does no layout for a new color if the widget has a shadow or an outline. Empennage must not add one. */
static void check_color_with_shadow(void)
{
    static const emp_style_t style = {.shadow = EMP_SHADOW_MD, .bg = EMP_BLUE_500, .margin_l = 1,
                                      .hover = {.bg = EMP_BLUE_600}, .pressed = {.margin_l = 2}};
    lv_obj_t *widget = add_widget(&style);
    lv_obj_t *child = lv_obj_create(widget);
    emp_check(emp_test_run(20) == EMP_OK, "the app draws the widget");
    int count = 0;
    emp_check(lv_obj_add_event_cb(widget, count_event, LV_EVENT_STYLE_CHANGED, &count) != NULL &&
                  lv_obj_add_event_cb(child, count_event, LV_EVENT_STYLE_CHANGED, &count) != NULL,
              "the test counts the changes");
    lv_obj_add_state(widget, LV_STATE_HOVERED);
    emp_check(background(widget) == 0x155DFCU && count == 0, "a hover that changes only a color causes no new layout");
    lv_obj_add_state(widget, LV_STATE_PRESSED);
    emp_check(count == 2, "a new margin causes one new layout");
    lv_obj_clean(emp_test_screen());
}

static void check_memory(void)
{
    static const emp_style_t style = {.pad = 2, .bg = EMP_BLUE_500, .shadow = EMP_SHADOW_MD,
                                      .hover = {.bg = EMP_BLUE_600, .pad = 3}, .focus = {.outline = 2},
                                      .pressed = {.bg = EMP_BLUE_700}, .disabled = {.opacity = 50}};
    lv_obj_t *widget = add_widget(&style);
    lv_group_add_obj(keyboard_group(), widget);
    emp_check(emp_test_run(20) == EMP_OK, "the app draws the widget");
    uint64_t before = 0;
    const uint32_t frames = emp_test_frame_count();
    bool passed = true;
    for (int i = 0; i < 5; i++) {
        if (i == 1) { /* In the first round, the Vulkan renderer makes a texture for the widget with opacity. */
            before = emp_test_own_allocation_count();
        }
        passed = passed && emp_test_mouse_move(60, 60) == EMP_OK && emp_test_run(20) == EMP_OK;
        passed = passed && emp_test_mouse_button(true) == EMP_OK && emp_test_run(20) == EMP_OK;
        passed = passed && emp_test_mouse_button(false) == EMP_OK && emp_test_run(20) == EMP_OK;
        lv_obj_set_disabled(widget, true);
        passed = passed && emp_test_run(20) == EMP_OK;
        lv_obj_set_disabled(widget, false);
        passed = passed && emp_test_mouse_move(300, 200) == EMP_OK && emp_test_run(20) == EMP_OK;
    }
    emp_check(passed && emp_test_frame_count() >= frames + 20U, "the app draws each state");
    emp_check(emp_test_own_allocation_count() == before, "a state change allocates nothing in Empennage");
    lv_obj_clean(emp_test_screen());
}

/* --- Image --- */

/* From left to right: base, hover, focus, pressed, disabled. Below: hover and focus, focus and pressed. */
static void check_states_image(void)
{
    static const emp_style_t page = {.bg = EMP_ZINC_100};
    static const emp_style_t button = {
        .bg = EMP_BLUE_500, .radius = EMP_RADIUS_LG,
        .hover = {.bg = EMP_BLUE_700},
        .focus = {.outline = 2, .outline_offset = 2, .outline_color = EMP_BLUE_500},
        .pressed = {.bg = EMP_BLUE_950},
        .disabled = {.opacity = 40},
    };
    static const unsigned int states[] = {0, 1, 2, 4, 8, 3, 6};
    lv_obj_t *screen = emp_test_screen();
    lv_obj_remove_style_all(screen);
    emp_check(emp_style_apply(screen, &page) == EMP_OK, "the screen accepts the style");
    for (int32_t i = 0; i < (int32_t)(sizeof(states) / sizeof(states[0])); i++) {
        lv_obj_t *widget = add_widget(&button);
        lv_obj_set_pos(widget, 15 + i % 5 * 60, 20 + i / 5 * 60);
        lv_obj_set_size(widget, 50, 40);
        lv_obj_set_state(widget, states_of(states[i]), true);
    }
    emp_check_image("style_states");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    check_mouse();
    check_keyboard();
    check_touch();
    check_combinations();
    check_joined_states();
    check_two_styles();
    check_lvgl_theme();
    check_part();
    check_geometry();
    check_before_first_frame();
    check_margin_with_shadow();
    check_text_with_shadow(&(emp_style_t){.shadow = EMP_SHADOW_MD, .hover = {.tracking = EMP_TRACKING_WIDEST}},
                           "the letter space of a state changes the width of a text");
    check_text_with_shadow(&(emp_style_t){.outline = 1, .hover = {.weight = EMP_WEIGHT_BOLD}},
                           "the weight of a state changes the width of a text");
    check_color_with_shadow();
    check_memory();
    check_states_image();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
