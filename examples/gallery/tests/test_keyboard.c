/* A user works with the full gallery with only the keyboard, and always sees the focus ring. */

#include "gallery_steps.h"

#include <string.h>

/* A child of a box can draw 4 logical pixels outside of it (box.h). The display scale is 1. */
enum { STEPS_MAX = 200, BOX_OUTSIDE = 4 };

/* Returns true if no parent up to the screen cuts the widget or its focus ring. A box also shows a ring outside of its
 * edge. A text can be wider than its label. */
static bool shows_ring(const lv_obj_t *widget)
{
    lv_area_t ring;
    lv_obj_get_coords(widget, &ring);
    const int32_t space =
        lv_obj_get_style_outline_width(widget, LV_PART_MAIN) + lv_obj_get_style_outline_pad(widget, LV_PART_MAIN);
    lv_area_increase(&ring, space, space);
    bool visible = true;
    for (const lv_obj_t *parent = lv_obj_get_parent(widget); parent != NULL && visible; parent = lv_obj_get_parent(parent)) {
        lv_area_t area;
        lv_obj_get_coords(parent, &area);
        const int32_t outside = lv_obj_is_overflow_visible(parent) ? BOX_OUTSIDE : 0;
        lv_area_increase(&area, outside, outside);
        visible = ring.x1 >= area.x1 && ring.y1 >= area.y1 && ring.x2 <= area.x2 && ring.y2 <= area.y2;
    }
    return visible;
}

/* Presses Tab from the navigation through the page until the focus is at the theme switch. */
static void check_page(const gallery_t *gallery)
{
    size_t components = 0;
    press(LV_KEY_NEXT, 0);
    emp_check(focused_widget(gallery) == gallery->content, "Tab goes from the navigation to the page");
    for (int i = 0; i < STEPS_MAX && focused_widget(gallery) != gallery->theme_switch; i++) {
        const lv_obj_t *widget = focused_widget(gallery);
        emp_check(lv_obj_has_state(widget, LV_STATE_FOCUS_KEY) && shows_ring(widget), "the user sees the full focus ring");
        components += is_inside(widget, gallery->content) ? 1U : 0U;
        press(LV_KEY_NEXT, 0);
    }
    emp_check(focused_widget(gallery) == gallery->theme_switch, "Tab comes to the theme switch after the page");
    emp_check((components == 0U) == gallery_page_at(gallery->page)->is_static, "Tab reaches the components of the page");
}

static void check_all_pages(gallery_t *gallery)
{
    tab_to(gallery, gallery->navigation);
    for (size_t i = 0; i < gallery_page_count(); i++) {
        const lv_obj_t *title = lv_obj_get_child(gallery->content, 0);
        emp_check(gallery->page == i && strcmp(lv_label_get_text(title), gallery_page_at(i)->title) == 0,
                  "the arrow key opens the next page");
        emp_check(shows_ring(lv_obj_get_child(gallery->navigation, (int32_t)i)), "the user sees the selected item");
        check_page(gallery);
        press(LV_KEY_NEXT, 0);
        emp_check(focused_widget(gallery) == gallery->navigation, "Tab goes from the theme switch to the navigation");
        press(LV_KEY_DOWN, 0);
    }
    emp_check(gallery->page == 0U, "the first page comes after the last page");
    press(LV_KEY_UP, 0);
    emp_check(gallery->page == gallery_page_count() - 1U, "the last page comes before the first page");
    press(LV_KEY_HOME, 0);
    emp_check(gallery->page == 0U, "Home opens the first page");
    press(LV_KEY_END, 0);
    emp_check(gallery->page == gallery_page_count() - 1U, "End opens the last page");
}

/* A page without a component scrolls with the arrow keys. */
static void check_scroll(gallery_t *gallery)
{
    tab_to(gallery, gallery->content);
    for (int i = 0; i < STEPS_MAX && lv_obj_get_scroll_bottom(gallery->content) > 0; i++) {
        press(LV_KEY_DOWN, 0);
    }
    emp_check(lv_obj_get_scroll_y(gallery->content) > 0 && lv_obj_get_scroll_bottom(gallery->content) <= 0,
              "the arrow keys scroll to the end of the page");
}

static bool is_dark(void)
{
    lv_color32_t color = {0};
    emp_check(emp_color_resolve((emp_color_t)EMP_BACKGROUND, &color) == EMP_OK, "the theme has a background");
    return color.red < 128U;
}

/* The last page has a text input. The text that the user types is the content that the theme must not change. */
static void check_theme_switch(gallery_t *gallery)
{
    tab_to(gallery, gallery->content);
    press(LV_KEY_NEXT, 0);
    lv_obj_t *input = focused_widget(gallery);
    emp_check(emp_accessibility_role(input) == EMP_ROLE_TEXT_INPUT && emp_test_text("!") == EMP_OK, "the user types");
    const size_t page = gallery->page;
    tab_to(gallery, gallery->theme_switch);
    emp_check(!is_dark(), "the first theme is light");
    emp_check(emp_test_text(" ") == EMP_OK && emp_test_run(1000) == EMP_OK && is_dark(), "Space selects the dark theme");
    emp_check(gallery->page == page && is_inside(input, gallery->content) &&
                  strchr(emp_text_input_text(input), '!') != NULL,
              "the page and its content stay the same");
    emp_check(emp_test_text(" ") == EMP_OK && emp_test_run(1000) == EMP_OK && !is_dark(), "Space selects the light theme");
}

int main(void)
{
    gallery_t gallery;
    start_gallery(&gallery, 800, 400);
    press(LV_KEY_NEXT, 0);
    emp_check(focused_widget(&gallery) == gallery.theme_switch, "the first Tab goes to the theme switch");
    check_scroll(&gallery);
    check_all_pages(&gallery);
    check_theme_switch(&gallery);
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
