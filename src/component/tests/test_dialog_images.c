/* Golden images of each variant of the dialog, in both themes. The UI behind it is visible through the overlay. */

#include "dialog_tools.h"

#include <stdio.h>

static const emp_dialog_button_t save_buttons[] = {
    {.text = "Cancel", .variant = EMP_BUTTON_OUTLINE},
    {.text = "Save", .variant = EMP_BUTTON_PRIMARY},
};
static const emp_dialog_button_t delete_buttons[] = {
    {.text = "Cancel", .variant = EMP_BUTTON_OUTLINE},
    {.text = "Delete", .variant = EMP_BUTTON_DANGER},
};

typedef struct picture {
    const char *name;
    emp_dialog_desc_t desc;
    bool content;
    int32_t height; /* the height of the window */
} picture_t;

static const picture_t pictures[] = {
    {"dialog_default",
     {.title = "Save the flight plan?", .text = "The plan has changes that are not saved.", .buttons = save_buttons,
      .button_count = 2},
     false, 320},
    {"dialog_danger",
     {.title = "Delete the flight plan?", .text = "You cannot get the plan back.", .buttons = delete_buttons,
      .button_count = 2, .variant = EMP_DIALOG_DANGER},
     false, 320},
    /* The text needs more than one line, and the panel has content of the app. */
    {"dialog_small",
     {.title = "Import",
      .text = "The file contains 12 routes. A route with the same name replaces the old one.",
      .buttons = save_buttons, .button_count = 2, .size = EMP_SIZE_SM},
     true, 320},
    /* The window is too small, thus the panel scrolls. */
    {"dialog_scroll",
     {.title = "Import", .text = "The file contains 12 routes.", .buttons = save_buttons, .button_count = 2}, true, 160},
};

static void add_background(void)
{
    static const emp_style_t style = {.flow = EMP_ROW_WRAP, .gap = 3, .pad = 4, .w = EMP_FULL, .h = EMP_FULL};
    lv_obj_t *box = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, &style) == EMP_OK, "the box accepts the style");
    for (int i = 0; i < 40; i++) {
        emp_check(emp_button_create(box, &(emp_button_desc_t){.text = "Behind", .variant = (emp_button_variant_t)(i % 5)}) != NULL,
                  "the app creates a button");
    }
}

static void add_content(const lv_obj_t *dialog)
{
    static const emp_style_t style = {.w = EMP_FULL, .h = 12, .bg = EMP_MUTED, .radius = EMP_RADIUS_MD, .pad = 3};
    lv_obj_t *box = lv_obj_create(emp_dialog_content(dialog));
    lv_obj_remove_style_all(box);
    lv_obj_t *label = lv_label_create(box);
    lv_label_set_text(label, "routes.txt");
    emp_check(emp_style_apply(box, &style) == EMP_OK, "the content accepts the style");
}

static void check_picture(const picture_t *picture, const emp_theme_t *theme)
{
    char name[64];
    const int length = snprintf(name, sizeof(name), "%s_%s", picture->name, theme->name);
    emp_check(length > 0 && (size_t)length < sizeof(name), "the name of the image is short");
    lv_obj_t *dialog = emp_dialog_create(emp_test_screen(), &picture->desc);
    emp_check(dialog != NULL && emp_test_resize(600, picture->height) == EMP_OK, "the dialog opens");
    if (picture->content) {
        add_content(dialog);
    }
    /* Tab shows the ring on a button. Transitions are at their end after this time. */
    press(LV_KEY_NEXT, 0);
    emp_check(emp_theme_set(theme) == EMP_OK && emp_test_run(1000) == EMP_OK, "the app shows the theme");
    emp_check_image(name);
    emp_check(emp_dialog_close(dialog) == EMP_OK, "the dialog closes");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 600, .height = 320}) == EMP_OK, "the test app starts");
    add_background();
    for (size_t i = 0; i < sizeof(pictures) / sizeof(pictures[0]); i++) {
        check_picture(&pictures[i], &emp_theme_light);
        check_picture(&pictures[i], &emp_theme_dark);
    }
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
