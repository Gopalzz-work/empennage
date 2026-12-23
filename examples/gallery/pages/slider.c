#include "gallery.h"
#include "gallery_tools.h"

static const char *const names[] = {"In the middle", "At the start", "At the end"};
static const double values[] = {50, 0, 100};

static lv_obj_t *create(lv_obj_t *parent, size_t variant, emp_size_t size)
{
    static const emp_style_t style = {.w = 32};
    return emp_slider_create(parent, &(emp_slider_desc_t){
                                         .value = values[variant], .size = size, .style = &style, .accessible_name = "Volume"});
}

static bool build(lv_obj_t *page)
{
    bool added = true;
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]) && added; i++) {
        added = gallery_add_states(page, names[i], create, i);
    }
    return added;
}

const gallery_page_t gallery_page_slider = {
    .name = "slider",
    .title = "Slider",
    .text = "Sets a number in a range. The arrow keys, Page Up, Page Down, Home and End move the knob.",
    .build = build,
};
