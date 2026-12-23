/* The values of a style follow the scales of Tailwind CSS v4. One spacing step is 4 logical pixels. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

static lv_obj_t *add_widget(const emp_style_t *style)
{
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    emp_check(emp_style_apply(widget, style) == EMP_OK, "the widget accepts the style");
    return widget;
}

/* --- Colors --- */

typedef struct color_case {
    emp_color_t color;
    uint32_t rgb;
    uint8_t alpha;
} color_case_t;

/* The RGB values come from the published list at browserstyle.com/tailwind-colors. */
static const color_case_t colors[] = {
    {EMP_RED_50, 0xFEF2F2, 255},     {EMP_RED_500, 0xFB2C36, 255},     {EMP_RED_950, 0x460809, 255},
    {EMP_BLUE_500, 0x2B7FFF, 255},   {EMP_BLUE_600, 0x155DFC, 255},    {EMP_GREEN_600, 0x00A63E, 255},
    {EMP_ZINC_200, 0xE4E4E7, 255},   {EMP_NEUTRAL_950, 0x0A0A0A, 255}, {EMP_MAUVE_500, 0x79697B, 255},
    {EMP_OLIVE_900, 0x1D1D16, 255},  {EMP_MIST_700, 0x394447, 255},    {EMP_TAUPE_950, 0x0C0A09, 255},
    {EMP_BLACK, 0x000000, 255},      {EMP_WHITE, 0xFFFFFF, 255},       {EMP_TRANSPARENT, 0x000000, 0},
    {EMP_RGB(0x123456), 0x123456, 255},
    {{.color = EMP_COLOR_ID_WHITE, .opacity = 50}, 0xFFFFFF, 128},
    {{.color = EMP_COLOR_ID_RGB, .rgb = 0x123456, .opacity = 1}, 0x123456, 3},
    /* The tokens of the light theme */
    {EMP_PRIMARY, 0x155DFC, 255},    {EMP_BORDER, 0xE4E4E7, 255},
    {EMP_OVERLAY, 0x000000, 128},
    {{.color = EMP_COLOR_ID_OVERLAY, .opacity = 50}, 0x000000, 64},
    /* The values that a web browser gives for color-mix(in srgb, #155DFC 85%, #09090B), and so on */
    {{.color = EMP_COLOR_ID_PRIMARY, .mix = 15}, 0x1350D8, 255},
    {{.color = EMP_COLOR_ID_WHITE, .mix = 10}, 0xE6E6E7, 255},
    {{.color = EMP_COLOR_ID_RGB, .rgb = 0x123456, .mix = 100}, 0x09090B, 255},
    {{.color = EMP_COLOR_ID_PRIMARY, .mix = 15, .opacity = 50}, 0x1350D8, 128},
    {{.color = EMP_COLOR_ID_TRANSPARENT, .mix = 50}, 0x000000, 0},
};

static void check_colors(void)
{
    bool all_equal = true;
    for (size_t i = 0; i < sizeof(colors) / sizeof(colors[0]); i++) {
        lv_color32_t value = {0};
        const emp_result_t result = emp_color_resolve(colors[i].color, &value);
        const uint32_t rgb = (uint32_t)value.red << 16U | (uint32_t)value.green << 8U | value.blue;
        all_equal = all_equal && result == EMP_OK && rgb == colors[i].rgb && value.alpha == colors[i].alpha;
    }
    emp_check(all_equal, "each color has its published RGB value and its opacity");

    lv_color32_t value = {0};
    emp_check(emp_color_resolve((emp_color_t){0}, &value) == EMP_ERROR_INVALID_ARGUMENT, "no color has no value");
    emp_check(emp_color_resolve((emp_color_t){.color = EMP_PALETTE_TAUPE + 11}, &value) == EMP_ERROR_INVALID_ARGUMENT,
              "a number after the last shade is not a color");
    emp_check(emp_color_resolve((emp_color_t)EMP_BLACK, NULL) == EMP_ERROR_INVALID_ARGUMENT,
              "the value needs a place");
}

/* --- Space --- */

static void check_space(void)
{
    static const emp_style_t style = {.pad = 4, .pad_x = 1.5, .pad_l = 0.5, .margin = 2, .margin_y = -1, .margin_b = 3};
    lv_obj_t *widget = add_widget(&style);
    emp_check(lv_obj_get_style_pad_top(widget, LV_PART_MAIN) == 16 &&
                  lv_obj_get_style_pad_bottom(widget, LV_PART_MAIN) == 16,
              "p-4 is 16 pixels");
    emp_check(lv_obj_get_style_pad_right(widget, LV_PART_MAIN) == 6, "px-1.5 is 6 pixels and stronger than p-4");
    emp_check(lv_obj_get_style_pad_left(widget, LV_PART_MAIN) == 2, "pl-0.5 is 2 pixels and stronger than px-1.5");
    emp_check(lv_obj_get_style_margin_left(widget, LV_PART_MAIN) == 8 &&
                  lv_obj_get_style_margin_right(widget, LV_PART_MAIN) == 8,
              "m-2 is 8 pixels");
    emp_check(lv_obj_get_style_margin_top(widget, LV_PART_MAIN) == -4, "-my-1 is -4 pixels");
    emp_check(lv_obj_get_style_margin_bottom(widget, LV_PART_MAIN) == 12, "mb-3 is 12 pixels");
}

/* --- Tokens --- */

static void check_radii(void)
{
    static const emp_radius_t radii[] = {EMP_RADIUS_NONE, EMP_RADIUS_XS,  EMP_RADIUS_SM,  EMP_RADIUS_MD,  EMP_RADIUS_LG,
                                         EMP_RADIUS_XL,   EMP_RADIUS_2XL, EMP_RADIUS_3XL, EMP_RADIUS_4XL,
                                         EMP_RADIUS_FULL};
    static const int32_t expected[] = {0, 2, 4, 6, 8, 12, 16, 24, 32, LV_RADIUS_CIRCLE};
    bool all_equal = true;
    for (size_t i = 0; i < sizeof(radii) / sizeof(radii[0]); i++) {
        const lv_obj_t *widget = add_widget(&(emp_style_t){.radius = radii[i]});
        all_equal = all_equal && lv_obj_get_style_radius(widget, LV_PART_MAIN) == expected[i];
    }
    emp_check(all_equal, "the radii are 0, 2, 4, 6, 8, 12, 16, 24 and 32 pixels, and round");
}

typedef struct shadow_case {
    emp_shadow_t shadow;
    int32_t offset_y;
    int32_t blur;
    int32_t spread;
    lv_opa_t opacity; /* 13: 5%, 26: 10%, 64: 25% */
} shadow_case_t;

/* The first layer of each shadow in theme.css. A blur of 0 needs a width of 1 in LVGL. */
static const shadow_case_t shadows[] = {
    {EMP_SHADOW_2XS, 1, 0, 0, 13},   {EMP_SHADOW_XS, 1, 2, 0, 13},    {EMP_SHADOW_SM, 1, 3, 0, 26},
    {EMP_SHADOW_MD, 4, 6, -1, 26},   {EMP_SHADOW_LG, 10, 15, -3, 26}, {EMP_SHADOW_XL, 20, 25, -5, 26},
    {EMP_SHADOW_2XL, 25, 50, -12, 64},
};

static void check_shadows(void)
{
    bool all_equal = true;
    for (size_t i = 0; i < sizeof(shadows) / sizeof(shadows[0]); i++) {
        const shadow_case_t *expected = &shadows[i];
        const lv_obj_t *widget = add_widget(&(emp_style_t){.shadow = expected->shadow});
        const int32_t width = expected->blur == 0 ? 1 : 2 * expected->blur;
        all_equal = all_equal && lv_obj_get_style_shadow_offset_x(widget, LV_PART_MAIN) == 0 &&
                    lv_obj_get_style_shadow_offset_y(widget, LV_PART_MAIN) == expected->offset_y &&
                    lv_obj_get_style_shadow_width(widget, LV_PART_MAIN) == width &&
                    lv_obj_get_style_shadow_spread(widget, LV_PART_MAIN) == expected->spread &&
                    lv_obj_get_style_shadow_opa(widget, LV_PART_MAIN) == expected->opacity;
    }
    emp_check(all_equal, "each shadow has the first layer of its Tailwind shadow");

    const lv_obj_t *widget = add_widget(&(emp_style_t){.shadow = EMP_SHADOW_NONE});
    emp_check(lv_obj_get_style_shadow_width(widget, LV_PART_MAIN) == 0, "shadow-none removes the shadow");
    static const emp_style_t blue = {.shadow = EMP_SHADOW_LG, .shadow_color = EMP_BLUE_500, .shadow_color.opacity = 50};
    widget = add_widget(&blue);
    emp_check(lv_obj_get_style_shadow_opa(widget, LV_PART_MAIN) == 128, "a shadow color replaces the opacity also");
}

static void check_lines(void)
{
    static const emp_style_t style = {.border = 2, .border_color = EMP_RED_500, .border_color.opacity = 50,
                                      .border_sides = EMP_SIDE_TOP | EMP_SIDE_LEFT, .outline = 1, .outline_offset = 4,
                                      .outline_color = EMP_RING, .opacity = 50};
    const lv_obj_t *widget = add_widget(&style);
    emp_check(lv_obj_get_style_border_width(widget, LV_PART_MAIN) == 2 &&
                  lv_obj_get_style_border_opa(widget, LV_PART_MAIN) == 128 &&
                  lv_obj_get_style_border_side(widget, LV_PART_MAIN) == (LV_BORDER_SIDE_TOP | LV_BORDER_SIDE_LEFT),
              "a border has a width, an opacity and sides");
    emp_check(lv_obj_get_style_outline_width(widget, LV_PART_MAIN) == 1 &&
                  lv_obj_get_style_outline_pad(widget, LV_PART_MAIN) == 4,
              "an outline has a width and an offset in pixels");
    emp_check(lv_obj_get_style_opa_layered(widget, LV_PART_MAIN) == 128, "opacity-50 is a half of 255");
}

/* --- Text --- */

/* LVGL has a space between the lines, thus the line height is the sum of that space and the height of the font. */
static int32_t line_height(const lv_obj_t *widget)
{
    return lv_font_get_line_height(lv_obj_get_style_text_font(widget, LV_PART_MAIN)) +
           lv_obj_get_style_text_line_space(widget, LV_PART_MAIN);
}

static void check_text_sizes(void)
{
    static const emp_text_size_t sizes[] = {EMP_TEXT_XS,  EMP_TEXT_SM,  EMP_TEXT_BASE, EMP_TEXT_LG,  EMP_TEXT_XL,
                                            EMP_TEXT_2XL, EMP_TEXT_3XL, EMP_TEXT_4XL,  EMP_TEXT_5XL, EMP_TEXT_6XL,
                                            EMP_TEXT_7XL, EMP_TEXT_8XL, EMP_TEXT_9XL};
    static const int32_t expected[] = {16, 20, 24, 28, 28, 32, 36, 40, 48, 60, 72, 96, 128};
    bool all_equal = true;
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        all_equal = all_equal && line_height(add_widget(&(emp_style_t){.text_size = sizes[i]})) == expected[i];
    }
    emp_check(all_equal, "each text size has the line height of Tailwind");

    static const emp_leading_t leadings[] = {EMP_LEADING_NONE,   EMP_LEADING_TIGHT,   EMP_LEADING_SNUG,
                                             EMP_LEADING_NORMAL, EMP_LEADING_RELAXED, EMP_LEADING_LOOSE};
    static const int32_t expected_leadings[] = {96, 120, 132, 144, 156, 192};
    all_equal = true;
    for (size_t i = 0; i < sizeof(leadings) / sizeof(leadings[0]); i++) {
        const lv_obj_t *widget = add_widget(&(emp_style_t){.text_size = EMP_TEXT_8XL, .leading = leadings[i]});
        all_equal = all_equal && line_height(widget) == expected_leadings[i];
    }
    emp_check(all_equal, "the line height is 1, 1.25, 1.375, 1.5, 1.625 or 2 times the font size");

    static const emp_tracking_t trackings[] = {EMP_TRACKING_TIGHTER, EMP_TRACKING_TIGHT, EMP_TRACKING_NORMAL,
                                               EMP_TRACKING_WIDE,    EMP_TRACKING_WIDER, EMP_TRACKING_WIDEST};
    static const int32_t expected_trackings[] = {-3, -2, 0, 2, 3, 6};
    all_equal = true;
    for (size_t i = 0; i < sizeof(trackings) / sizeof(trackings[0]); i++) {
        const lv_obj_t *widget = add_widget(&(emp_style_t){.text_size = EMP_TEXT_6XL, .tracking = trackings[i]});
        all_equal = all_equal && lv_obj_get_style_text_letter_space(widget, LV_PART_MAIN) == expected_trackings[i];
    }
    emp_check(all_equal, "the letter space is -0.05, -0.025, 0, 0.025, 0.05 or 0.1 times the font size");
}

/* --- Display scale --- */

static void check_scale(void)
{
    static const emp_style_t style = {.pad = 4, .border = 1, .radius = EMP_RADIUS_LG, .text_size = EMP_TEXT_SM};
    const lv_obj_t *widget = add_widget(&style);
    emp_check(emp_test_set_scale(1.5f) == EMP_OK, "the scale changes");
    emp_check(lv_obj_get_style_pad_top(widget, LV_PART_MAIN) == 24 &&
                  lv_obj_get_style_border_width(widget, LV_PART_MAIN) == 2 &&
                  lv_obj_get_style_radius(widget, LV_PART_MAIN) == 12 && line_height(widget) == 30,
              "the values follow the display scale");
    emp_check(emp_test_set_scale(0.5f) == EMP_OK && lv_obj_get_style_border_width(widget, LV_PART_MAIN) == 1,
              "a border does not disappear at a small scale");
}

int main(void)
{
    lv_color32_t value = {0};
    emp_check(emp_color_resolve((emp_color_t)EMP_BLACK, &value) == EMP_ERROR_NOT_STARTED,
              "a color has no value before the start");
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_colors();
    check_space();
    check_radii();
    check_shadows();
    check_lines();
    check_text_sizes();
    check_scale();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
