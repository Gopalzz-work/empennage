#include "gallery.h"
#include "gallery_tools.h"

static const char *const variants[] = {
    [EMP_LABEL_BODY] = "Body",       [EMP_LABEL_TITLE] = "Title", [EMP_LABEL_HEADING] = "Heading",
    [EMP_LABEL_CAPTION] = "Caption", [EMP_LABEL_MUTED] = "Muted",
};

static bool build(lv_obj_t *page)
{
    lv_obj_t *section = gallery_add_section(page, "Variants");
    bool added = true;
    for (size_t i = 0; i < sizeof(variants) / sizeof(variants[0]) && added; i++) {
        added = emp_label_create(gallery_add_cell(section, variants[i]),
                                 &(emp_label_desc_t){.text = "Flight plan", .variant = (emp_label_variant_t)i}) != NULL;
    }
    static const emp_style_t full_width = {.w = EMP_FULL};
    static const char *const text = "A label with a width breaks a long text into lines. Without a width, the label is as "
                                    "wide as its text, and the text has one line.";
    section = gallery_add_section(page, "Long text");
    return added && emp_label_create(section, &(emp_label_desc_t){.text = text, .style = &full_width}) != NULL;
}

const gallery_page_t gallery_page_label = {
    .name = "label",
    .title = "Label",
    .text = "Shows a text. It has no states and no sizes.",
    .build = build,
    .is_static = true,
};
