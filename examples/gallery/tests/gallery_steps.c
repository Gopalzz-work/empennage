#include "gallery_steps.h"

enum { TABS_MAX = 200 };

void start_gallery(gallery_t *gallery, int32_t width, int32_t height)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = width, .height = height}) == EMP_OK, "the test app starts");
    emp_check(gallery_create(gallery, emp_test_screen()) == EMP_OK, "the app creates the gallery");
    emp_check(emp_test_run(1000) == EMP_OK, "the app shows the gallery");
}

void press(uint32_t key, uint32_t modifiers)
{
    emp_check(emp_test_key(key, modifiers) == EMP_OK && emp_test_run(0) == EMP_OK, "the user presses a key");
}

lv_obj_t *focused_widget(const gallery_t *gallery)
{
    return lv_group_get_focused(lv_obj_get_group(gallery->navigation));
}

bool is_inside(const lv_obj_t *widget, const lv_obj_t *parent)
{
    const lv_obj_t *place = widget != NULL ? lv_obj_get_parent(widget) : NULL;
    while (place != NULL && place != parent) {
        place = lv_obj_get_parent(place);
    }
    return place != NULL;
}

void tab_to(const gallery_t *gallery, const lv_obj_t *widget)
{
    for (int i = 0; i < TABS_MAX && focused_widget(gallery) != widget; i++) {
        press(LV_KEY_NEXT, 0);
    }
    emp_check(focused_widget(gallery) == widget, "Tab reaches the widget");
}
