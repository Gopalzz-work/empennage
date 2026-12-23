/* The overlay of the inspector: the areas of a widget and the panel. */

#include <empennage/devtools.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>

static const emp_style_t page = {.name = "page", .flow = EMP_ROW};
static const emp_style_t box = {
    .name = "box", .w = 30, .h = 22, .margin = 3, .margin_l = 8, .pad = 5, .pad_t = 2, .border = 8,
    .border_sides = EMP_SIDE_LEFT | EMP_SIDE_BOTTOM, .bg = EMP_WHITE,
};
static const emp_style_t title = {.name = "title", .text_size = EMP_TEXT_LG, .hover = {.text_color = EMP_BLUE_600}};

static void click(float x, float y)
{
    emp_check(emp_test_mouse_move(x, y) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK,
              "the user clicks");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 640, .height = 360}) == EMP_OK, "the test app starts");
    lv_obj_t *screen = emp_test_screen();
    emp_check(emp_style_apply(screen, &page) == EMP_OK, "the screen accepts the style");
    lv_obj_t *widget = lv_obj_create(screen);
    lv_obj_remove_style_all(widget);
    lv_obj_t *label = lv_label_create(widget);
    lv_label_set_text_static(label, "Label");
    emp_check(emp_style_apply(widget, &box) == EMP_OK && emp_style_apply(label, &title) == EMP_OK,
              "the widgets accept the styles");

    emp_check(emp_inspector_start(0) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  emp_test_key(EMP_KEY_F12, 0) == EMP_OK,
              "the inspector opens");
    click(140, 70);
    emp_check_image("inspector_box");
    emp_check(emp_test_mouse_wheel(-3) == EMP_OK, "the user turns the wheel");
    emp_check_image("inspector_scrolled");
    click(70, 35);
    emp_check_image("inspector_label");
    emp_check(emp_test_key(EMP_KEY_F12, 0) == EMP_OK, "the inspector closes");
    emp_check_image("inspector_closed");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
