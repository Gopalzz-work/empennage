#include "gallery.h"
#include "gallery_tools.h"

/* The colors of the theme. A color with a text color is an area for text. */
typedef struct swatch {
    const char *name;
    emp_color_t color;
    emp_color_t text;
} swatch_t;

static const swatch_t areas[] = {
    {"background", EMP_BACKGROUND, EMP_FOREGROUND},    {"card", EMP_CARD, EMP_CARD_FOREGROUND},
    {"popover", EMP_POPOVER, EMP_POPOVER_FOREGROUND},  {"primary", EMP_PRIMARY, EMP_PRIMARY_FOREGROUND},
    {"secondary", EMP_SECONDARY, EMP_SECONDARY_FOREGROUND}, {"muted", EMP_MUTED, EMP_MUTED_FOREGROUND},
    {"accent", EMP_ACCENT, EMP_ACCENT_FOREGROUND},     {"danger", EMP_DANGER, EMP_DANGER_FOREGROUND},
};

static const swatch_t others[] = {
    {.name = "border", .color = EMP_BORDER},       {.name = "input", .color = EMP_INPUT},
    {.name = "ring", .color = EMP_RING},           {.name = "selection", .color = EMP_SELECTION},
    {.name = "overlay", .color = EMP_OVERLAY},
};

/* More columns in a wider window */
static const emp_style_t grid_style = {
    .flow = EMP_GRID, .cols = 2, .gap = 3, .w = EMP_FULL, .h = EMP_FIT, .sm = {.cols = 3}, .lg = {.cols = 4}};

static bool add_swatches(lv_obj_t *page, const char *title, const swatch_t *swatches, size_t count)
{
    lv_obj_t *grid = gallery_add_box(gallery_add_section(page, title), &grid_style);
    bool added = grid != NULL;
    for (size_t i = 0; i < count && added; i++) {
        /* A color without a text color has its name below it. */
        const bool is_area = swatches[i].text.color != 0U;
        const emp_style_t cell_style = {.flow = EMP_COLUMN, .gap = 1, .h = EMP_FIT, .justify_self = EMP_STRETCH};
        const emp_style_t area_style = {
            .w = EMP_FULL, .h = is_area ? 14.0f : 8.0f, .pad = 3, .radius = EMP_RADIUS_MD,
            .border = 1, .border_color = EMP_BORDER, .bg = swatches[i].color, .text_color = swatches[i].text};
        lv_obj_t *cell = gallery_add_box(grid, &cell_style);
        lv_obj_t *area = gallery_add_box(cell, &area_style);
        added = area != NULL && emp_label_create(is_area ? area : cell, &(emp_label_desc_t){
                                                                            .text = swatches[i].name,
                                                                            .variant = EMP_LABEL_CAPTION}) != NULL;
    }
    return added;
}

static bool build(lv_obj_t *page)
{
    return add_swatches(page, "Areas with text", areas, sizeof(areas) / sizeof(areas[0])) &&
           add_swatches(page, "Other colors", others, sizeof(others) / sizeof(others[0]));
}

const gallery_page_t gallery_page_colors = {
    .name = "colors",
    .title = "Colors",
    .text = "The color tokens of the theme. Change the theme to see their other values.",
    .build = build,
    .is_static = true,
};
