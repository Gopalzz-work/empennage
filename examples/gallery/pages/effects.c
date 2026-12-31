#include "gallery.h"
#include "gallery_tools.h"

typedef struct shadow {
    const char *name;
    emp_shadow_t shadow;
} shadow_t;

typedef struct radius {
    const char *name;
    emp_radius_t radius;
} radius_t;

static const shadow_t shadows[] = {
    {"2xs", EMP_SHADOW_2XS}, {"xs", EMP_SHADOW_XS}, {"sm", EMP_SHADOW_SM},   {"md", EMP_SHADOW_MD},
    {"lg", EMP_SHADOW_LG},   {"xl", EMP_SHADOW_XL}, {"2xl", EMP_SHADOW_2XL},
};

static const radius_t radii[] = {
    {"none", EMP_RADIUS_NONE}, {"xs", EMP_RADIUS_XS},   {"sm", EMP_RADIUS_SM},   {"md", EMP_RADIUS_MD},
    {"lg", EMP_RADIUS_LG},     {"xl", EMP_RADIUS_XL},   {"2xl", EMP_RADIUS_2XL}, {"3xl", EMP_RADIUS_3XL},
    {"4xl", EMP_RADIUS_4XL},   {"full", EMP_RADIUS_FULL},
};

/* A box cuts all that is more than 4 logical pixels outside of its edge, thus it has space for the shadow. */
static const emp_style_t shadow_space = {.pad_x = 6, .pad_t = 2, .pad_b = 14, .w = EMP_FIT, .h = EMP_FIT};

static bool build(lv_obj_t *page)
{
    lv_obj_t *section = gallery_add_section(page, "Shadows");
    bool added = true;
    for (size_t i = 0; i < sizeof(shadows) / sizeof(shadows[0]) && added; i++) {
        lv_obj_t *space = gallery_add_box(gallery_add_cell(section, shadows[i].name), &shadow_space);
        added = gallery_add_box(space, &(emp_style_t){.w = 16, .h = 16, .bg = EMP_POPOVER, .radius = EMP_RADIUS_LG,
                                                      .border = 1, .border_color = EMP_BORDER,
                                                      .shadow = shadows[i].shadow}) != NULL;
    }
    section = gallery_add_section(page, "Corner radius");
    for (size_t i = 0; i < sizeof(radii) / sizeof(radii[0]) && added; i++) {
        added = gallery_add_box(gallery_add_cell(section, radii[i].name),
                                &(emp_style_t){.w = 24, .h = 20, .bg = EMP_PRIMARY, .radius = radii[i].radius}) != NULL;
    }
    return added;
}

const gallery_page_t gallery_page_effects = {
    .name = "effects",
    .title = "Shadow and radius",
    .text = "The shadows and the corner radii of the theme.",
    .build = build,
    .is_static = true,
};
