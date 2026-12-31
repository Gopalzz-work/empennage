#include "gallery.h"
#include "gallery_tools.h"

static const emp_style_t row_style = {.name = "sample row", .flow = EMP_ROW, .items = EMP_CENTER, .gap = 3};
static const emp_style_t column_style = {.name = "sample column", .flow = EMP_COLUMN, .gap = 3};

/* A box has no look of its own. The style makes a card from it. */
static const emp_style_t card_style = {
    .name = "sample card",
    .flow = EMP_COLUMN, .gap = 3, .pad = 4,
    .bg = EMP_MUTED, .radius = EMP_RADIUS_LG, .border = 1, .border_color = EMP_BORDER,
};

typedef struct sample {
    const char *caption;
    const emp_style_t *style;
} sample_t;

static const sample_t samples[] = {{"Row", &row_style}, {"Column", &column_style}, {"Card", &card_style}};

static bool build(lv_obj_t *page)
{
    lv_obj_t *section = gallery_add_section(page, "Layouts");
    bool added = true;
    for (size_t i = 0; i < sizeof(samples) / sizeof(samples[0]) && added; i++) {
        lv_obj_t *box = gallery_add_box(gallery_add_cell(section, samples[i].caption), samples[i].style);
        added = emp_label_create(box, &(emp_label_desc_t){.text = "Flight plan"}) != NULL &&
                emp_button_create(box, &(emp_button_desc_t){.text = "Open"}) != NULL &&
                emp_button_create(box, &(emp_button_desc_t){.text = "Close", .variant = EMP_BUTTON_OUTLINE}) != NULL;
    }
    return added;
}

const gallery_page_t gallery_page_box = {
    .name = "box",
    .title = "Box",
    .text = "Arranges other widgets. Without a style, it is not visible. Press Tab: the focus ring of a widget at the edge "
            "is complete.",
    .build = build,
};
