#include "gallery.h"
#include "gallery_tools.h"

typedef struct text_size {
    const char *name;
    emp_text_size_t size;
} text_size_t;

typedef struct weight {
    const char *name;
    emp_weight_t weight;
} weight_t;

static const text_size_t sizes[] = {
    {"xs", EMP_TEXT_XS},   {"sm", EMP_TEXT_SM},   {"base", EMP_TEXT_BASE}, {"lg", EMP_TEXT_LG},   {"xl", EMP_TEXT_XL},
    {"2xl", EMP_TEXT_2XL}, {"3xl", EMP_TEXT_3XL}, {"4xl", EMP_TEXT_4XL},   {"5xl", EMP_TEXT_5XL}, {"6xl", EMP_TEXT_6XL},
    {"7xl", EMP_TEXT_7XL}, {"8xl", EMP_TEXT_8XL}, {"9xl", EMP_TEXT_9XL},
};

static const weight_t weights[] = {
    {"thin", EMP_WEIGHT_THIN},     {"extralight", EMP_WEIGHT_EXTRALIGHT}, {"light", EMP_WEIGHT_LIGHT},
    {"normal", EMP_WEIGHT_NORMAL}, {"medium", EMP_WEIGHT_MEDIUM},         {"semibold", EMP_WEIGHT_SEMIBOLD},
    {"bold", EMP_WEIGHT_BOLD},     {"extrabold", EMP_WEIGHT_EXTRABOLD},   {"black", EMP_WEIGHT_BLACK},
};

static bool add_text(lv_obj_t *section, const char *name, const emp_style_t *style)
{
    return emp_label_create(gallery_add_cell(section, name), &(emp_label_desc_t){.text = "Ag", .style = style}) != NULL;
}

static bool build(lv_obj_t *page)
{
    lv_obj_t *section = gallery_add_section(page, "Text sizes");
    bool added = true;
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]) && added; i++) {
        added = add_text(section, sizes[i].name, &(emp_style_t){.text_size = sizes[i].size});
    }
    section = gallery_add_section(page, "Weights");
    for (size_t i = 0; i < sizeof(weights) / sizeof(weights[0]) && added; i++) {
        added = add_text(section, weights[i].name,
                         &(emp_style_t){.text_size = EMP_TEXT_3XL, .weight = weights[i].weight});
    }
    return added;
}

const gallery_page_t gallery_page_typography = {
    .name = "typography",
    .title = "Typography",
    .text = "The text sizes and the font weights of the theme.",
    .build = build,
    .is_static = true,
};
