/* The blocks sm, md and lg follow the width of the window. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

static lv_obj_t *add_widget(lv_obj_t *parent, const emp_style_t *style)
{
    lv_obj_t *widget = lv_obj_create(parent);
    lv_obj_remove_style_all(widget);
    emp_check(emp_style_apply(widget, style) == EMP_OK, "the widget accepts the style");
    return widget;
}

static uint32_t background(const lv_obj_t *widget)
{
    return lv_color_to_u32(lv_obj_get_style_bg_color(widget, LV_PART_MAIN)) & 0xFFFFFFU;
}

static const emp_style_t colors = {
    .bg = EMP_RGB(0x000001),
    .sm = {.bg = EMP_RGB(0x000002)},
    .md = {.bg = EMP_RGB(0x000003)},
    .lg = {.bg = EMP_RGB(0x000004)},
};

/* --- Limits --- */

/* Checks the logical widths immediately below and at each limit, without a call to a style function. */
static void check_limits(float scale)
{
    static const struct {
        int32_t width;
        uint32_t color;
    } cases[] = {{639, 1}, {640, 2}, {767, 2}, {768, 3}, {1023, 3}, {1024, 4}, {320, 1}};
    lv_obj_t *widget = add_widget(emp_test_screen(), &colors);
    emp_check(emp_test_set_scale(scale) == EMP_OK, "the window gets the display scale");
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        emp_check(emp_test_resize(cases[i].width, 100) == EMP_OK, "the window gets the size");
        char description[80];
        (void)lv_snprintf(description, sizeof(description), "the block for the width %d at the scale %d%%",
                          (int)cases[i].width, (int)(scale * 100.0f + 0.5f));
        emp_check(background(widget) == cases[i].color, description);
    }
    lv_obj_delete(widget);
}

/* A new display scale keeps the logical width, thus it keeps the block. */
static void check_scale_change(void)
{
    emp_check(emp_test_set_scale(1.0f) == EMP_OK && emp_test_resize(700, 100) == EMP_OK, "the window is 700 pixels wide");
    lv_obj_t *widget = add_widget(emp_test_screen(), &colors);
    emp_check(background(widget) == 2U, "a new widget uses the current width");
    emp_check(emp_test_set_scale(2.0f) == EMP_OK && background(widget) == 2U,
              "a window with 1400 display pixels and 700 logical pixels uses the block sm");
    emp_check(emp_test_set_scale(1.0f) == EMP_OK, "the display scale changes back");
    lv_obj_delete(widget);
}

/* --- Order --- */

static void check_order(void)
{
    static const emp_style_t first = {.pad = 1, .border = 1, .sm = {.pad_x = 2}, .lg = {.border = EMP_ZERO},
                                      .hover = {.pad_t = 5}};
    static const emp_style_t second = {.pad = 4, .md = {.pad = 3}};
    lv_obj_t *widget = add_widget(emp_test_screen(), &first);
    emp_check(emp_style_apply(widget, &second) == EMP_OK, "the widget accepts a second style");
    emp_check(emp_test_resize(640, 100) == EMP_OK && lv_obj_get_style_pad_left(widget, LV_PART_MAIN) == 8 &&
                  lv_obj_get_style_pad_top(widget, LV_PART_MAIN) == 16,
              "the block sm of an earlier style is stronger than a later base block");
    emp_check(emp_test_resize(1024, 100) == EMP_OK && lv_obj_get_style_pad_left(widget, LV_PART_MAIN) == 12 &&
                  lv_obj_get_style_pad_top(widget, LV_PART_MAIN) == 12 &&
                  lv_obj_get_style_border_width(widget, LV_PART_MAIN) == 0,
              "a wide window joins all width blocks");
    lv_obj_add_state(widget, LV_STATE_HOVERED);
    emp_check(lv_obj_get_style_pad_top(widget, LV_PART_MAIN) == 20 &&
                  lv_obj_get_style_pad_left(widget, LV_PART_MAIN) == 12,
              "a state block is stronger than all width blocks");
    lv_obj_delete(widget);
}

/* --- Geometry, inherited text and windows --- */

static void check_geometry(void)
{
    static const emp_style_t box = {.pad = 1, .md = {.pad = 5, .text_size = EMP_TEXT_4XL}};
    static const emp_style_t wide_text = {.tracking = EMP_TRACKING_WIDE};
    lv_obj_t *widget = add_widget(emp_test_screen(), &box);
    lv_obj_set_size(widget, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_t *child = add_widget(widget, &wide_text);
    lv_obj_set_size(child, 50, 20);
    emp_check(emp_test_resize(767, 100) == EMP_OK && emp_test_run(20) == EMP_OK && lv_obj_get_width(widget) == 58,
              "a small window has a small padding");
    emp_check(lv_obj_get_style_text_letter_space(child, LV_PART_MAIN) == 0, "the child uses the default text size");
    emp_check(emp_test_resize(768, 100) == EMP_OK && emp_test_run(20) == EMP_OK && lv_obj_get_width(widget) == 90,
              "a larger window has a larger padding");
    emp_check(lv_obj_get_style_text_letter_space(child, LV_PART_MAIN) == 1,
              "the child inherits the text size of the width block");
    lv_obj_delete(widget);
}

static void check_two_windows(void)
{
    emp_window_t *window = NULL;
    emp_check(emp_window_open(&(emp_window_desc_t){.width = 1100, .height = 100}, &window) == EMP_OK,
              "a second window opens");
    emp_check(emp_test_resize(320, 100) == EMP_OK, "the first window is small");
    const lv_obj_t *small = add_widget(emp_test_screen(), &colors);
    const lv_obj_t *large = add_widget(emp_window_screen(window), &colors);
    emp_check(background(small) == 1U && background(large) == 4U, "each widget uses the width of its window");
    emp_check(emp_window_set_size(window, 800, 100) == EMP_OK && background(small) == 1U && background(large) == 3U,
              "a new size of one window does not change the other window");
    emp_check(emp_window_close(window) == EMP_OK, "the second window closes");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 100}) == EMP_OK, "the test app starts");
    check_limits(1.0f);
    check_limits(1.5f);
    check_limits(1.1f); /* 640 * 1.1 is 704, but 704 / 1.1f is a little less than 640. */
    check_scale_change();
    check_order();
    check_geometry();
    check_two_windows();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
