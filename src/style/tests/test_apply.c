/* Styles on a widget: the order, values that are not set, forced zeros, parts, inherited text and the limit. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

static const emp_style_t card = {.name = "card", .pad = 4, .bg = EMP_BLUE_500, .border = 2};

static lv_obj_t *add_widget(lv_obj_t *parent)
{
    lv_obj_t *widget = lv_obj_create(parent);
    lv_obj_remove_style_all(widget);
    return widget;
}

static void apply(lv_obj_t *widget, const emp_style_t *style)
{
    emp_check(emp_style_apply(widget, style) == EMP_OK, "the widget accepts the style");
}

static int32_t pad_top(const lv_obj_t *widget)
{
    return lv_obj_get_style_pad_top(widget, LV_PART_MAIN);
}

static int32_t pad_left(const lv_obj_t *widget)
{
    return lv_obj_get_style_pad_left(widget, LV_PART_MAIN);
}

static uint32_t background(const lv_obj_t *widget)
{
    return lv_color_to_u32(lv_obj_get_style_bg_color(widget, LV_PART_MAIN)) & 0xFFFFFFU;
}

/* --- Order --- */

static void check_order(void)
{
    static const emp_style_t compact = {.pad = 1};
    lv_obj_t *widget = add_widget(emp_test_screen());
    apply(widget, &card);
    apply(widget, &compact);
    emp_check(pad_top(widget) == 4, "a later style replaces an earlier style");
    emp_check(background(widget) == 0x2B7FFF && lv_obj_get_style_border_width(widget, LV_PART_MAIN) == 2,
              "a field that is not set in the later style keeps its value");
    apply(widget, &card);
    emp_check(pad_top(widget) == 16, "a style that the app applies again becomes the last one");
}

static void check_sides(void)
{
    static const emp_style_t left = {.pad_l = 8, .pad_t = 8, .margin_l = 8};
    static const emp_style_t horizontal = {.pad_x = 2};
    static const emp_style_t all = {.pad = 1, .margin = 1};
    lv_obj_t *widget = add_widget(emp_test_screen());
    apply(widget, &left);
    apply(widget, &horizontal);
    emp_check(pad_left(widget) == 8 && pad_top(widget) == 32, "a later field for two sides replaces only these sides");
    apply(widget, &all);
    emp_check(pad_left(widget) == 4 && pad_top(widget) == 4 &&
                  lv_obj_get_style_margin_left(widget, LV_PART_MAIN) == 4,
              "a later field for all sides replaces the fields for one side");
}

/* --- Zero --- */

static void check_zero(void)
{
    static const emp_style_t nothing = {.pad = 0, .border = 0};
    static const emp_style_t zero = {.pad = EMP_ZERO, .border = EMP_ZERO, .bg = EMP_TRANSPARENT,
                                     .radius = EMP_RADIUS_NONE, .margin = EMP_ZERO, .outline_offset = EMP_ZERO,
                                     .opacity = EMP_ZERO};
    lv_obj_t *widget = add_widget(emp_test_screen());
    apply(widget, &card);
    apply(widget, &nothing);
    emp_check(pad_top(widget) == 16 && lv_obj_get_style_border_width(widget, LV_PART_MAIN) == 2,
              "a field with the value 0 is not set");
    apply(widget, &zero);
    emp_check(pad_top(widget) == 0 && lv_obj_get_style_border_width(widget, LV_PART_MAIN) == 0 &&
                  lv_obj_get_style_bg_opa(widget, LV_PART_MAIN) == LV_OPA_TRANSP &&
                  lv_obj_get_style_opa_layered(widget, LV_PART_MAIN) == LV_OPA_TRANSP,
              "the special zero value forces zero");

    /* The theme of LVGL gives a plain widget a padding and a border. */
    lv_obj_t *themed = lv_obj_create(emp_test_screen());
    const int32_t theme_pad = pad_top(themed);
    apply(themed, &nothing);
    emp_check(theme_pad > 0 && pad_top(themed) == theme_pad, "a field that is not set keeps the value of LVGL");
    apply(themed, &zero);
    emp_check(pad_top(themed) == 0 && lv_obj_get_style_border_width(themed, LV_PART_MAIN) == 0,
              "a forced zero also replaces the value of LVGL");
}

/* --- Remove --- */

static void check_remove(void)
{
    static const emp_style_t compact = {.pad = 1};
    static const emp_style_t compact_copy = {.name = "copy", .pad = 1};
    lv_obj_t *widget = add_widget(emp_test_screen());
    apply(widget, &card);
    apply(widget, &compact);
    emp_check(emp_style_remove(widget, &compact_copy) == EMP_OK, "the values select the style to remove, not the name");
    emp_check(pad_top(widget) == 16, "the earlier style is visible again");
    emp_check(emp_style_remove(widget, &compact) == EMP_ERROR_INVALID_ARGUMENT,
              "a style that the widget does not have is an error");
    emp_check(emp_style_remove(widget, &card) == EMP_OK && pad_top(widget) == 0, "the last style leaves no values");
    apply(widget, &card);
    emp_check(pad_top(widget) == 16, "the widget accepts a style again");
}

static void check_lvgl_styles(void)
{
    static const emp_style_t compact = {.pad = 1};
    lv_obj_t *widget = add_widget(emp_test_screen());
    apply(widget, &card);
    lv_obj_remove_style_all(widget);
    apply(widget, &card);
    emp_check(pad_top(widget) == 16, "a style works again after lv_obj_remove_style_all");

    lv_obj_set_style_pad_top(widget, 77, LV_PART_MAIN);
    apply(widget, &compact);
    emp_check(pad_top(widget) == 77 && pad_left(widget) == 4, "a local style of LVGL is stronger");
}

/* --- Parts --- */

static void check_parts(void)
{
    static const emp_style_t knob = {.bg = EMP_RED_500, .opacity = 50};
    lv_obj_t *slider = lv_slider_create(emp_test_screen());
    const uint32_t main_color = background(slider);
    emp_check(emp_style_apply_part(slider, LV_PART_KNOB, &knob) == EMP_OK, "a part accepts a style");
    emp_check((lv_color_to_u32(lv_obj_get_style_bg_color(slider, LV_PART_KNOB)) & 0xFFFFFFU) == 0xFB2C36 &&
                  background(slider) == main_color,
              "the style changes only this part");
    emp_check(lv_obj_get_style_opa(slider, LV_PART_KNOB) == 128, "a part can be partly transparent");
    apply(slider, &knob);
    emp_check(emp_style_remove(slider, &knob) == EMP_OK && background(slider) == main_color &&
                  lv_obj_get_style_opa(slider, LV_PART_KNOB) == LV_OPA_COVER,
              "the app removes a style from all parts");
    emp_check(emp_style_apply_part(slider, LV_PART_ANY, &knob) == EMP_ERROR_INVALID_ARGUMENT,
              "a style needs one part");
    emp_check(emp_style_apply_part(slider, (lv_part_t)LV_STATE_PRESSED, &knob) == EMP_ERROR_INVALID_ARGUMENT,
              "a state is not a part");
}

/* --- Inherited text fields --- */

static int32_t line_height(const lv_obj_t *widget)
{
    return lv_font_get_line_height(lv_obj_get_style_text_font(widget, LV_PART_MAIN)) +
           lv_obj_get_style_text_line_space(widget, LV_PART_MAIN);
}

static void check_inherited_text(void)
{
    static const emp_style_t large = {.text_size = EMP_TEXT_8XL, .text_color = EMP_RED_500};
    static const emp_style_t small = {.text_size = EMP_TEXT_6XL};
    static const emp_style_t bold = {.weight = EMP_WEIGHT_BOLD};
    static const emp_style_t loose = {.leading = EMP_LEADING_LOOSE};
    lv_obj_t *parent = add_widget(emp_test_screen());
    lv_obj_t *plain = add_widget(add_widget(parent));
    lv_obj_t *child = add_widget(plain);
    apply(child, &bold);
    emp_check(line_height(child) == 24, "without other styles, the text size is 16 pixels with a line height of 24");
    apply(parent, &large);
    emp_check(line_height(plain) == 96 && line_height(child) == 96, "the children inherit the text size");
    emp_check((lv_color_to_u32(lv_obj_get_style_text_color(child, LV_PART_MAIN)) & 0xFFFFFFU) == 0xFB2C36,
              "the children inherit the text color");
    apply(child, &loose);
    emp_check(line_height(child) == 192, "the line height uses the inherited text size");
    apply(parent, &small);
    emp_check(line_height(child) == 120, "the children follow a later style of the parent");
    emp_check(emp_style_remove(parent, &small) == EMP_OK && line_height(child) == 192,
              "the children follow a removed style of the parent");
}

/* --- Limit --- */

static void check_limit(void)
{
    lv_obj_t *widget = add_widget(emp_test_screen());
    bool all_applied = true;
    for (int i = 1; i <= EMP_STYLES_MAX; i++) {
        all_applied = all_applied && emp_style_apply(widget, &(emp_style_t){.pad = (float)i}) == EMP_OK;
    }
    emp_check(all_applied, "a widget accepts 16 styles");
    emp_check(emp_style_apply(widget, &(emp_style_t){.pad = 17}) == EMP_ERROR_LIMIT_REACHED && pad_top(widget) == 64,
              "style 17 is an error, and the widget does not change");
    emp_check(emp_style_apply(widget, &(emp_style_t){.pad = 3}) == EMP_OK && pad_top(widget) == 12,
              "a style that the widget already has needs no new place");
    emp_check(emp_style_apply_part(widget, LV_PART_SCROLLBAR, &(emp_style_t){.pad = 17}) == EMP_OK,
              "each part has its own limit");
}

/* --- Arguments and life time --- */

static void check_arguments(void)
{
    lv_obj_t *widget = add_widget(emp_test_screen());
    emp_check(emp_style_apply(NULL, &card) == EMP_ERROR_INVALID_ARGUMENT, "a style needs a widget");
    emp_check(emp_style_apply(widget, NULL) == EMP_ERROR_INVALID_ARGUMENT, "a widget needs a style");
    emp_check(emp_style_remove(widget, NULL) == EMP_ERROR_INVALID_ARGUMENT, "the removal needs a style");
}

static void check_deletion(void)
{
    lv_obj_t *parent = add_widget(emp_test_screen());
    lv_obj_t *other = add_widget(emp_test_screen());
    lv_obj_t *child = add_widget(parent);
    {
        emp_style_t local = card; /* The style is a local variable. */
        apply(parent, &local);
        apply(child, &local);
        apply(other, &local);
        local.pad = 100;
    }
    lv_obj_delete(parent);
    emp_check(emp_test_run(20) == EMP_OK && pad_top(other) == 16, "a deleted widget does not change other widgets");
}

int main(void)
{
    emp_check(emp_style_apply(NULL, &card) == EMP_ERROR_NOT_STARTED, "a style needs a running app");
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_order();
    check_sides();
    check_zero();
    check_remove();
    check_lvgl_styles();
    check_parts();
    check_inherited_text();
    check_limit();
    check_arguments();
    check_deletion();

    /* A display that Empennage did not open still has widgets with styles when the style module stops. */
    lv_display_t *display = lv_display_create(100, 100);
    emp_check(display != NULL, "the app makes its own display");
    if (display != NULL) {
        apply(lv_display_get_screen_active(display), &card);
    }
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts again");
    lv_obj_t *widget = add_widget(emp_test_screen());
    apply(widget, &card);
    emp_check(pad_top(widget) == 16 && emp_test_stop() == EMP_OK, "the styles work after a new start");
    return emp_check_exit_code();
}
