#include "gallery_tools.h"

static const emp_style_t section_style = {
    .name = "gallery section",
    .flow = EMP_COLUMN, .gap = 3, .pad = 4, .w = EMP_FULL, .h = EMP_FIT,
    .bg = EMP_CARD, .text_color = EMP_CARD_FOREGROUND, .radius = EMP_RADIUS_LG, .border = 1, .border_color = EMP_BORDER,
};

static const emp_style_t samples_style = {
    .name = "gallery samples",
    .flow = EMP_ROW_WRAP, .gap_x = 4, .gap_y = 3, .w = EMP_FULL, .h = EMP_FIT,
};

/* A focus ring needs 4 logical pixels around its widget, and LVGL cuts it at the edge of the parent. */
static const emp_style_t cell_style = {
    .name = "gallery cell",
    .flow = EMP_COLUMN, .gap = 2, .pad = 1, .w = EMP_FIT, .h = EMP_FIT,
};

static const emp_style_t caption_style = {.text_color = EMP_MUTED_FOREGROUND};

/* --- Errors --- */

static emp_result_t first_error;

bool gallery_check(emp_result_t result)
{
    if (first_error == EMP_OK) {
        first_error = result;
    }
    return result == EMP_OK;
}

emp_result_t gallery_take_error(void)
{
    const emp_result_t error = first_error;
    first_error = EMP_OK;
    return error != EMP_OK ? error : EMP_ERROR_OUT_OF_MEMORY; /* A function of LVGL gives no reason. */
}

/* A create function of Empennage returned the widget. For NULL, emp_last_error has the reason. */
static lv_obj_t *check_created(lv_obj_t *widget)
{
    if (widget == NULL) {
        (void)gallery_check(emp_last_error());
    }
    return widget;
}

/* --- Parts --- */

lv_obj_t *gallery_add_box(lv_obj_t *parent, const emp_style_t *style)
{
    lv_obj_t *box = parent != NULL ? lv_obj_create(parent) : NULL;
    if (box == NULL) {
        (void)gallery_check(EMP_ERROR_OUT_OF_MEMORY); /* If the parent is NULL, there is an error already. */
        return NULL;
    }
    lv_obj_remove_style_all(box);
    lv_obj_set_scrollable(box, false);
    lv_obj_set_clickable(box, false);
    return gallery_check(emp_style_apply(box, style)) ? box : NULL;
}

lv_obj_t *gallery_add_section(lv_obj_t *page, const char *title)
{
    lv_obj_t *section = gallery_add_box(page, &section_style);
    const emp_label_desc_t desc = {.text = title, .variant = EMP_LABEL_HEADING};
    if (check_created(emp_label_create(section, &desc)) == NULL) {
        return NULL;
    }
    return gallery_add_box(section, &samples_style);
}

lv_obj_t *gallery_add_cell(lv_obj_t *section, const char *caption)
{
    lv_obj_t *cell = gallery_add_box(section, &cell_style);
    const emp_label_desc_t desc = {.text = caption, .variant = EMP_LABEL_CAPTION, .style = &caption_style};
    return check_created(emp_label_create(cell, &desc)) != NULL ? cell : NULL;
}

/* --- States --- */

typedef struct sample {
    const char *caption;
    emp_size_t size;
    lv_state_t states;
    bool fixed; /* The gallery forces the state, and the user cannot change it. */
} sample_t;

/* LV_STATE_FOCUS_KEY is the focus from the keyboard, which shows the ring. */
static const sample_t samples[] = {
    {"Default", EMP_SIZE_MD, LV_STATE_DEFAULT, false},
    {"Hover", EMP_SIZE_MD, LV_STATE_HOVERED, true},
    {"Focus", EMP_SIZE_MD, (lv_state_t)(LV_STATE_FOCUSED | LV_STATE_FOCUS_KEY), true},
    {"Pressed", EMP_SIZE_MD, (lv_state_t)(LV_STATE_HOVERED | LV_STATE_PRESSED), true},
    {"Disabled", EMP_SIZE_MD, LV_STATE_DISABLED, false},
    {"Small", EMP_SIZE_SM, LV_STATE_DEFAULT, false},
    {"Large", EMP_SIZE_LG, LV_STATE_DEFAULT, false},
};

/* The mouse and the Tab key ignore the widget. */
static lv_obj_tree_walk_res_t ignore_input(lv_obj_t *widget, void *user_data)
{
    (void)user_data;
    lv_obj_set_clickable(widget, false);
    if (lv_obj_get_group(widget) != NULL) {
        lv_group_remove_obj(widget);
    }
    return LV_OBJ_TREE_WALK_NEXT;
}

bool gallery_add_states(lv_obj_t *page, const char *title, gallery_create_fn_t create, size_t variant)
{
    lv_obj_t *section = gallery_add_section(page, title);
    for (size_t i = 0; i < sizeof(samples) / sizeof(samples[0]); i++) {
        lv_obj_t *cell = gallery_add_cell(section, samples[i].caption);
        lv_obj_t *widget = check_created(create(cell, variant, samples[i].size));
        if (widget == NULL) {
            return false;
        }
        if (samples[i].fixed) {
            lv_obj_tree_walk(widget, ignore_input, NULL);
        }
        lv_obj_add_state(widget, samples[i].states);
    }
    return true;
}
