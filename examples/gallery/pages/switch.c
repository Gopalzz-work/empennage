#include "gallery.h"
#include "gallery_tools.h"

static lv_obj_t *create(lv_obj_t *parent, size_t on, emp_size_t size)
{
    return emp_switch_create(parent, &(emp_switch_desc_t){.text = "Option", .size = size, .on = on != 0U});
}

static bool build(lv_obj_t *page)
{
    return gallery_add_states(page, "Off", create, 0) && gallery_add_states(page, "On", create, 1);
}

const gallery_page_t gallery_page_switch = {
    .name = "switch",
    .title = "Switch",
    .text = "Turns a setting on or off immediately. Space and a click change it.",
    .build = build,
};
