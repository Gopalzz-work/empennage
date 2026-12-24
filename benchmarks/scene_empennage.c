/* The scene with the styles and the components of Empennage. */

#include "scene.h"

#include <empennage/empennage.h>

static const emp_style_t page_style = {
    .name = "page", .flow = EMP_ROW_WRAP, .gap = 2, .pad = 4, .w = EMP_FULL, .h = EMP_FULL, .bg = EMP_BACKGROUND,
};
static const emp_style_t card_style = {
    .name = "card", .flow = EMP_COLUMN, .justify = EMP_BETWEEN, .pad = 2, .w = 37.5f, .h = 31.5f,
    .bg = EMP_CARD, .text_color = EMP_CARD_FOREGROUND, .border = 1, .border_color = EMP_BORDER,
    .radius = EMP_RADIUS_LG, .shadow = EMP_SHADOW_SM,
};
static const emp_style_t row_style = {
    .name = "card row", .flow = EMP_ROW, .justify = EMP_BETWEEN, .items = EMP_CENTER, .w = EMP_FULL, .h = EMP_FIT,
};
static const emp_style_t badge_style = {
    .name = "badge", .flow = EMP_ROW, .pad_x = 2, .w = EMP_FIT, .h = EMP_FIT, .radius = EMP_RADIUS_FULL,
    .bg = EMP_SECONDARY, .text_color = EMP_SECONDARY_FOREGROUND,
};
static const emp_style_t title_style = {.name = "card title", .weight = EMP_WEIGHT_MEDIUM};
static const emp_style_t caption_style = {.name = "card caption", .text_color = EMP_MUTED_FOREGROUND};

static emp_result_t start(lv_display_t *display)
{
    (void)display;
    return EMP_OK;
}

static void stop(void)
{
}

static emp_result_t add_box(lv_obj_t *parent, const emp_style_t *style, lv_obj_t **box)
{
    *box = lv_obj_create(parent);
    if (*box == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_remove_style_all(*box);
    lv_obj_set_scrollable(*box, false);
    lv_obj_set_clickable(*box, false);
    return emp_style_apply(*box, style);
}

static emp_result_t add_label(lv_obj_t *parent, const char *text, emp_label_variant_t variant,
                              const emp_style_t *style)
{
    const emp_label_desc_t desc = {.text = text, .variant = variant, .style = style};
    return emp_label_create(parent, &desc) != NULL ? EMP_OK : emp_last_error();
}

/* The row with the title and the badge */
static emp_result_t add_header(lv_obj_t *card, const card_text_t *text)
{
    lv_obj_t *header = NULL;
    lv_obj_t *badge = NULL;
    emp_result_t result = add_box(card, &row_style, &header);
    if (result == EMP_OK) {
        result = add_label(header, text->title, EMP_LABEL_BODY, &title_style);
    }
    if (result == EMP_OK) {
        result = add_box(header, &badge_style, &badge);
    }
    return result == EMP_OK ? add_label(badge, text->badge, EMP_LABEL_CAPTION, NULL) : result;
}

static emp_result_t add_buttons(lv_obj_t *card, lv_obj_t **buttons)
{
    lv_obj_t *actions = NULL;
    const emp_result_t result = add_box(card, &row_style, &actions);
    if (result != EMP_OK) {
        return result;
    }
    const emp_button_desc_t edit = {.text = "Edit", .size = EMP_SIZE_SM, .variant = EMP_BUTTON_SECONDARY};
    buttons[0] = emp_button_create(actions, &(emp_button_desc_t){.text = "Open", .size = EMP_SIZE_SM});
    buttons[1] = buttons[0] != NULL ? emp_button_create(actions, &edit) : NULL;
    return buttons[1] != NULL ? EMP_OK : emp_last_error();
}

static emp_result_t add_card(lv_obj_t *page, size_t index, scene_t *scene)
{
    card_text_t text;
    scene_card_text(index, &text);
    lv_obj_t *card = NULL;
    emp_result_t result = add_box(page, &card_style, &card);
    if (result == EMP_OK) {
        result = add_header(card, &text);
    }
    if (result == EMP_OK) {
        result = add_label(card, text.value, EMP_LABEL_HEADING, NULL);
    }
    if (result == EMP_OK) {
        result = add_label(card, text.caption, EMP_LABEL_CAPTION, &caption_style);
    }
    return result == EMP_OK ? add_buttons(card, &scene->buttons[index * SCENE_BUTTONS_IN_CARD]) : result;
}

static emp_result_t create(lv_obj_t *screen, scene_t *scene)
{
    emp_result_t result = add_box(screen, &page_style, &scene->page);
    if (result != EMP_OK) {
        return result;
    }
    lv_obj_set_scrollable(scene->page, true);
    for (size_t i = 0; i < SCENE_CARDS && result == EMP_OK; i++) {
        result = add_card(scene->page, i, scene);
    }
    return result;
}

static emp_result_t set_dark(bool dark)
{
    return emp_theme_set(dark ? &emp_theme_dark : &emp_theme_light);
}

static lv_obj_t *create_button(lv_obj_t *parent, const char *text)
{
    return emp_button_create(parent, &(emp_button_desc_t){.text = text, .size = EMP_SIZE_SM});
}

const scene_ui_t scene_empennage = {
    .key = "empennage",
    .name = "Empennage",
    .start = start,
    .stop = stop,
    .create = create,
    .set_dark = set_dark,
    .create_button = create_button,
};
