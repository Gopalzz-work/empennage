#include "gallery.h"
#include "gallery_tools.h"

static lv_obj_t *create(lv_obj_t *parent, size_t is_empty, emp_size_t size)
{
    static const char *const cities[] = {"Berlin", "Bremen", "Essen", "Hamburg", "Kiel", "Leipzig", "Munich", "Rostock"};
    static const emp_style_t style = {.w = 36};
    return emp_select_create(parent, &(emp_select_desc_t){
                                         .items = cities,
                                         .item_count = sizeof(cities) / sizeof(cities[0]),
                                         .selected = 3,
                                         .placeholder = is_empty != 0U ? "City" : NULL,
                                         .size = size,
                                         .style = &style,
                                         .accessible_name = "City",
                                     });
}

static bool build(lv_obj_t *page)
{
    return gallery_add_states(page, "With a value", create, 0) && gallery_add_states(page, "Placeholder", create, 1);
}

const gallery_page_t gallery_page_select = {
    .name = "select",
    .title = "Select",
    .text = "Selects one value from a list. Enter, Space, an arrow key and a click open the list.",
    .build = build,
    .opens = true,
};
