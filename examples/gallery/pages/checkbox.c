#include "gallery.h"
#include "gallery_tools.h"

static lv_obj_t *create(lv_obj_t *parent, size_t checked, emp_size_t size)
{
    return emp_checkbox_create(parent, &(emp_checkbox_desc_t){.text = "Option", .size = size, .checked = checked != 0U});
}

static bool build(lv_obj_t *page)
{
    return gallery_add_states(page, "Not checked", create, 0) && gallery_add_states(page, "Checked", create, 1);
}

const gallery_page_t gallery_page_checkbox = {
    .name = "checkbox",
    .title = "Checkbox",
    .text = "Selects an option. Space and a click change it.",
    .build = build,
};
