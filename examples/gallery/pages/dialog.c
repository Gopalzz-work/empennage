#include "gallery.h"
#include "gallery_tools.h"

#include <stdint.h>

typedef struct sample {
    const char *text;
    emp_size_t size;
} sample_t;

static const sample_t sizes[] = {{"Medium", EMP_SIZE_MD}, {"Small", EMP_SIZE_SM}, {"Large", EMP_SIZE_LG}};

static void open_dialog(lv_obj_t *button, emp_dialog_variant_t variant, emp_size_t size)
{
    static const emp_dialog_button_t save[] = {
        {.text = "Cancel", .variant = EMP_BUTTON_OUTLINE},
        {.text = "Save", .variant = EMP_BUTTON_PRIMARY},
    };
    static const emp_dialog_button_t discard[] = {
        {.text = "Cancel", .variant = EMP_BUTTON_OUTLINE},
        {.text = "Delete", .variant = EMP_BUTTON_DANGER},
    };
    const bool danger = variant == EMP_DIALOG_DANGER;
    const emp_dialog_desc_t desc = {
        .title = danger ? "Delete the flight plan?" : "Save the flight plan?",
        .text = danger ? "You cannot get the plan back." : "The plan has changes that are not saved.",
        .buttons = danger ? discard : save,
        .button_count = 2,
        .variant = variant,
        .size = size,
        .dismissible = true,
    };
    (void)emp_dialog_create(button, &desc); /* The log has the reason of an error. */
}

static void open_default(lv_obj_t *button, void *user_data)
{
    open_dialog(button, EMP_DIALOG_DEFAULT, (emp_size_t)(uintptr_t)user_data);
}

static void open_danger(lv_obj_t *button, void *user_data)
{
    open_dialog(button, EMP_DIALOG_DANGER, (emp_size_t)(uintptr_t)user_data);
}

/* Adds one button for each size of the dialog. */
static bool add_buttons(lv_obj_t *page, const char *title, void (*open)(lv_obj_t *button, void *user_data))
{
    lv_obj_t *section = gallery_add_section(page, title);
    bool added = true;
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]) && added; i++) {
        added = emp_button_create(gallery_add_cell(section, sizes[i].text),
                                  &(emp_button_desc_t){.text = "Open", .variant = EMP_BUTTON_OUTLINE, .on_click = open,
                                                       .user_data = (void *)(uintptr_t)sizes[i].size}) != NULL;
    }
    return added;
}

static bool build(lv_obj_t *page)
{
    return add_buttons(page, "Default", open_default) && add_buttons(page, "Danger", open_danger);
}

const gallery_page_t gallery_page_dialog = {
    .name = "dialog",
    .title = "Dialog",
    .text = "Asks a question above the UI. Tab stays in the dialog. Escape and a click beside the dialog close it.",
    .build = build,
    .opens = true,
};
