/* The mouse wheel and a finger scroll the page. The position is beside the components and on a text, because a component
 * passes the wheel to the page in each case. */

#include "gallery_steps.h"

enum { WIDTH = 800, HEIGHT = 600, STEP = 100, BESIDE = 4 };

/* Opens the page again, thus it is at its top. Returns the distance that one step of the wheel must move it. */
static int32_t open_at_top(gallery_t *gallery, size_t page)
{
    emp_check(gallery_open_page(gallery, page) == EMP_OK && emp_test_run(0) == EMP_OK, "the app opens a page");
    return LV_CLAMP(0, lv_obj_get_scroll_bottom(gallery->content), STEP);
}

static void check_wheel(gallery_t *gallery, size_t page, float x, float y)
{
    const int32_t distance = open_at_top(gallery, page);
    emp_check(emp_test_mouse_move(x, y) == EMP_OK && emp_test_mouse_wheel(-1.0f) == EMP_OK, "the user turns the wheel");
    emp_check(lv_obj_get_scroll_y(gallery->content) == distance, "the wheel scrolls the page");
}

static void check_finger(gallery_t *gallery, size_t page, float x, float y)
{
    enum { MOVES = 10, MOVE = 10 };
    const int32_t distance = open_at_top(gallery, page);
    emp_check(emp_test_touch(1, true, x, y) == EMP_OK, "a finger touches the page");
    for (int i = 1; i <= MOVES; i++) {
        emp_check(emp_test_touch(1, true, x, y - (float)(i * MOVE)) == EMP_OK && emp_test_run(20) == EMP_OK,
                  "the finger moves up");
    }
    emp_check(lv_obj_get_scroll_y(gallery->content) >= distance / 2, "the page follows the finger");
    emp_check(emp_test_touch(1, false, x, y - (float)(MOVES * MOVE)) == EMP_OK && emp_test_run(1000) == EMP_OK,
              "the finger leaves the page");
}

/* In a low window, the list of the pages scrolls. The position is in its padding, beside the items. */
static void check_navigation(const gallery_t *gallery)
{
    enum { LOW_HEIGHT = 320, MOVES = 20 };
    emp_check(emp_test_resize(WIDTH, LOW_HEIGHT) == EMP_OK && emp_test_run(1000) == EMP_OK, "the window is low");
    lv_area_t list;
    lv_obj_get_coords(gallery->navigation, &list);
    const float x = (float)(list.x1 + BESIDE);
    const float y = (float)(list.y1 + lv_area_get_height(&list) / 2);
    lv_obj_scroll_to_y(gallery->navigation, 0, LV_ANIM_OFF);
    emp_check(emp_test_mouse_move(x, y) == EMP_OK, "the mouse is beside the items");
    emp_check(lv_obj_get_scroll_bottom(gallery->navigation) > 0, "the list is higher than the window");
    emp_check(emp_test_mouse_wheel(-1.0f) == EMP_OK && lv_obj_get_scroll_y(gallery->navigation) > 0,
              "the wheel scrolls the list");
    lv_obj_scroll_to_y(gallery->navigation, 0, LV_ANIM_OFF);
    emp_check(emp_test_touch(1, true, x, y) == EMP_OK, "a finger touches the list");
    for (int i = 1; i <= MOVES; i++) {
        emp_check(emp_test_touch(1, true, x, y - (float)(i * BESIDE)) == EMP_OK && emp_test_run(20) == EMP_OK,
                  "the finger moves up");
    }
    emp_check(lv_obj_get_scroll_y(gallery->navigation) > 0, "the list follows the finger");
    emp_check(emp_test_touch(1, false, x, y - (float)(MOVES * BESIDE)) == EMP_OK, "the finger leaves the list");
}

int main(void)
{
    gallery_t gallery;
    start_gallery(&gallery, WIDTH, HEIGHT);
    int scrolled = 0;
    for (size_t page = 0; page < gallery_page_count(); page++) {
        scrolled += open_at_top(&gallery, page) > 0 ? 1 : 0;
        lv_area_t content;
        lv_area_t title;
        lv_obj_get_coords(gallery.content, &content);
        lv_obj_get_coords(lv_obj_get_child(gallery.content, 0), &title);
        const float middle = (float)(content.y1 + lv_area_get_height(&content) / 2);
        check_wheel(&gallery, page, (float)(content.x1 + BESIDE), middle);
        check_wheel(&gallery, page, (float)(title.x1 + BESIDE), (float)(title.y1 + BESIDE));
        check_finger(&gallery, page, (float)(content.x1 + BESIDE), middle);
    }
    emp_check(scrolled > 0, "a page is higher than the window");

    /* A click beside the components does not take the focus from a component. */
    lv_obj_t *focused = gallery.theme_switch;
    tab_to(&gallery, focused);
    lv_area_t content;
    lv_obj_get_coords(gallery.content, &content);
    emp_check(emp_test_mouse_move((float)(content.x1 + BESIDE), (float)(content.y1 + BESIDE)) == EMP_OK &&
                  emp_test_mouse_button(true) == EMP_OK && emp_test_mouse_button(false) == EMP_OK,
              "the user clicks beside the components");
    emp_check(focused_widget(&gallery) == focused, "the component keeps the focus");
    check_navigation(&gallery);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
