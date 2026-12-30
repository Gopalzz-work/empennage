/* A plain LVGL widget follows the display scale if the app sets its size again. docs/display-scale.md shows this code. */

#include <empennage/style.h>
#include <empennage/testkit.h>
#include <lvgl.h>

/* The sizes in logical pixels: 200 x 40 */
static void set_bar_size(lv_obj_t *bar)
{
    const lv_display_t *display = lv_obj_get_display(bar);
    lv_obj_set_size(bar, lv_display_dpx(display, 200), lv_display_dpx(display, 40));
}

static void change_scale(lv_event_t *event)
{
    set_bar_size(lv_event_get_user_data(event));
}

static lv_obj_t *create_bar(lv_obj_t *parent)
{
    lv_obj_t *bar = lv_bar_create(parent);
    if (bar == NULL) {
        return NULL;
    }
    set_bar_size(bar);
    if (lv_display_add_event_cb(lv_obj_get_display(bar), change_scale, LV_EVENT_RESOLUTION_CHANGED, bar) == NULL) {
        lv_obj_delete(bar);
        return NULL;
    }
    return bar;
}

/* The display does not know the widget. Without this step, it calls change_scale with a deleted widget. */
static void delete_bar(lv_obj_t *bar)
{
    (void)lv_display_remove_event_cb_with_user_data(lv_obj_get_display(bar), change_scale, bar);
    lv_obj_delete(bar);
}

static int32_t height_of(lv_obj_t *widget)
{
    lv_obj_update_layout(widget);
    return lv_obj_get_height(widget);
}

static bool has_size(lv_obj_t *widget, int32_t width, int32_t height)
{
    lv_obj_update_layout(widget);
    return lv_obj_get_width(widget) == width && lv_obj_get_height(widget) == height;
}

static void check_sizes(void)
{
    static const struct {
        float scale;
        int32_t seven; /* display pixels for 7 logical pixels */
        int32_t width;
        int32_t height;
    } monitors[] = {{1.0F, 7, 200, 40}, {1.5F, 11, 300, 60}, {2.0F, 14, 400, 80}, {1.0F, 7, 200, 40}};
    const lv_display_t *display = lv_obj_get_display(emp_test_screen());
    lv_obj_t *bar = create_bar(emp_test_screen());
    emp_check(bar != NULL, "the app makes a plain widget");
    for (size_t i = 0; i < sizeof(monitors) / sizeof(monitors[0]); i++) {
        emp_check(emp_test_set_scale(monitors[i].scale) == EMP_OK && emp_test_run(20) == EMP_OK, "the scale changes");
        emp_check(lv_display_dpx(display, 7) == monitors[i].seven, "LVGL changes logical pixels into display pixels");
        emp_check(has_size(bar, monitors[i].width, monitors[i].height), "the plain widget follows the scale");
    }
    delete_bar(bar);
    emp_check(emp_test_set_scale(2.0F) == EMP_OK && emp_test_run(20) == EMP_OK, "the scale changes without the widget");
}

static void check_text(void)
{
    static const emp_style_t text = {.text_size = EMP_TEXT_BASE};
    emp_check(emp_test_set_scale(1.0F) == EMP_OK && emp_test_run(20) == EMP_OK, "the scale is 1");
    lv_obj_t *bitmap = lv_label_create(emp_test_screen());
    lv_obj_t *styled = lv_label_create(emp_test_screen());
    lv_obj_set_style_text_font(bitmap, &lv_font_montserrat_14, 0);
    emp_check(emp_style_apply(styled, &text) == EMP_OK, "a plain label accepts a style");
    const int32_t bitmap_height = height_of(bitmap);
    const int32_t styled_height = height_of(styled);
    emp_check(emp_test_set_scale(2.0F) == EMP_OK && emp_test_run(20) == EMP_OK, "the scale is 2");
    emp_check(height_of(bitmap) == bitmap_height, "a bitmap font does not follow the scale");
    emp_check(height_of(styled) >= 2 * styled_height - 2 && height_of(styled) <= 2 * styled_height + 2,
              "a text size of a style follows the scale");
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_sizes();
    check_text();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
