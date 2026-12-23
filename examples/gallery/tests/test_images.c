/* The golden images of each page in both themes. The test opens the pages with the keyboard.
 * The images do not show the navigation. Thus a new page adds its own images and changes no other image. */

#include "gallery_steps.h"

#include <stdio.h>

enum {
    WIDTH = 640,
    HEIGHT = 240,
    HEIGHT_MAX = 3000
};

static const char *const themes[] = {"light", "dark"};

/* An idle page draws nothing: no cursor blinks, and no transition runs. Thus an image does not depend on the time. */
static void check_idle(void)
{
    const uint32_t frames = emp_test_frame_count();
    emp_check(emp_test_run(2000) == EMP_OK && emp_test_frame_count() == frames, "an idle page draws no frame");
}

static void check_themes(gallery_t *gallery, const char *page, const char *suffix)
{
    for (size_t i = 0; i < sizeof(themes) / sizeof(themes[0]); i++) {
        char name[64];
        const int length = snprintf(name, sizeof(name), "%s%s_%s", page, suffix, themes[i]);
        emp_check(length > 0 && (size_t)length < sizeof(name), "the name of the image is short");
        /* Transitions are at their end after this time. */
        emp_check(gallery_set_dark(gallery, i == 1U) == EMP_OK && emp_test_run(1000) == EMP_OK, "the app shows the theme");
        emp_check_image(name);
    }
}

/* Makes the window so high that the page does not scroll. The display scale is 1. */
static void fit_window(const gallery_t *gallery)
{
    emp_check(emp_test_resize(WIDTH, HEIGHT) == EMP_OK && emp_test_run(0) == EMP_OK, "the window is low");
    const int32_t height = HEIGHT + LV_MAX(lv_obj_get_scroll_bottom(gallery->content), 0);
    emp_check(height <= HEIGHT_MAX && emp_test_resize(WIDTH, height) == EMP_OK && emp_test_run(1000) == EMP_OK &&
                  lv_obj_get_scroll_bottom(gallery->content) <= 0,
              "the window shows the full page");
}

/* The user opens the first component of the page with the keyboard. */
static void check_open(gallery_t *gallery, const gallery_page_t *page)
{
    tab_to(gallery, gallery->content);
    press(LV_KEY_NEXT, 0);
    const lv_obj_t *component = focused_widget(gallery);
    emp_check(is_inside(component, gallery->content), "Tab reaches the first component of the page");
    const lv_obj_t *layer = lv_layer_top();
    const uint32_t count = lv_obj_get_child_count(layer);
    press(LV_KEY_ENTER, 0);
    emp_check(lv_obj_get_child_count(layer) == count + 1U, "Enter opens something above the UI");
    check_themes(gallery, page->name, "_open");
    press(LV_KEY_ESC, 0);
    emp_check(lv_obj_get_child_count(layer) == count && focused_widget(gallery) == component,
              "Escape closes it, and the focus returns");
}

int main(void)
{
    gallery_t gallery;
    start_gallery(&gallery, WIDTH, HEIGHT);
    tab_to(&gallery, gallery.navigation);
    for (size_t i = 0; i < gallery_page_count(); i++) {
        const gallery_page_t *page = gallery_page_at(i);
        emp_check(gallery.page == i, "the gallery shows the page");
        lv_obj_set_hidden(gallery.navigation, true);
        fit_window(&gallery);
        check_themes(&gallery, page->name, "");
        check_idle();
        if (page->opens) {
            check_open(&gallery, page);
        }
        lv_obj_set_hidden(gallery.navigation, false);
        tab_to(&gallery, gallery.navigation);
        press(LV_KEY_DOWN, 0);
    }
    emp_check(gallery.page == 0U, "the first page comes after the last page");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
