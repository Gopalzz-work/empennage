#include "gallery.h"
#include "gallery_tools.h"

static const char *const variants[] = {
    [EMP_BUTTON_PRIMARY] = "Primary", [EMP_BUTTON_SECONDARY] = "Secondary", [EMP_BUTTON_OUTLINE] = "Outline",
    [EMP_BUTTON_GHOST] = "Ghost",     [EMP_BUTTON_DANGER] = "Danger",
};

static lv_obj_t *create(lv_obj_t *parent, size_t variant, emp_size_t size)
{
    return emp_button_create(parent, &(emp_button_desc_t){
                                         .text = "Button", .variant = (emp_button_variant_t)variant, .size = size});
}

static bool build(lv_obj_t *page)
{
    bool added = true;
    for (size_t i = 0; i < sizeof(variants) / sizeof(variants[0]) && added; i++) {
        added = gallery_add_states(page, variants[i], create, i);
    }
    return added;
}

const gallery_page_t gallery_page_button = {
    .name = "button",
    .title = "Button",
    .text = "Starts an action. Enter, Space and a click press it.",
    .build = build,
};
