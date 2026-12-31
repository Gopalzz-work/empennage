#include "ui.h"

#include <stdio.h>

enum { INPUT_MAX = 60 }; /* characters. A character has 4 bytes or fewer. */

static const emp_style_t page = {.flow = EMP_COLUMN, .pad = 6, .gap = 4};
static const emp_style_t field = {.flow = EMP_COLUMN, .gap = 1.5, .w = EMP_FULL};
static const emp_style_t full_width = {.w = EMP_FULL};

static struct {
    lv_obj_t *name;
    lv_obj_t *email;
    lv_obj_t *message;
} form;

/* Returns true if the user wrote a text. If not, the input shows the error state. */
static bool check_input(lv_obj_t *input)
{
    const bool filled = emp_text_input_text(input)[0] != '\0';
    (void)emp_text_input_set_error(input, !filled); /* The log has the reason of an error. */
    return filled;
}

static void save(void)
{
    const bool has_name = check_input(form.name);
    const bool has_email = check_input(form.email);
    char text[2 * 4 * INPUT_MAX + 16] = "Write a name and an email address.";
    if (has_name && has_email) {
        /* Your app keeps the contact here. */
        (void)snprintf(text, sizeof(text), "Saved %s, %s.", emp_text_input_text(form.name), emp_text_input_text(form.email));
    }
    (void)emp_label_set_text(form.message, text);
}

static void click_save(lv_obj_t *button, void *user_data)
{
    (void)button;
    (void)user_data;
    save();
}

/* The user pressed Enter in an input. */
static void submit(lv_obj_t *input, const char *text, void *user_data)
{
    (void)input;
    (void)text;
    (void)user_data;
    save();
}

/* Adds a text and an input below it. Returns NULL after an error, and emp_last_error has the code. */
static lv_obj_t *add_input(lv_obj_t *parent, const char *name, const char *placeholder)
{
    lv_obj_t *box = emp_box_create(parent, &(emp_box_desc_t){.style = &field});
    if (box == NULL || emp_label_create(box, &(emp_label_desc_t){.text = name}) == NULL) {
        return NULL;
    }
    const emp_text_input_desc_t input = {.placeholder = placeholder, .max_length = INPUT_MAX, .on_submit = submit,
                                         .accessible_name = name, .style = &full_width};
    return emp_text_input_create(box, &input);
}

emp_result_t create_ui(lv_obj_t *screen)
{
    const emp_result_t result = emp_style_apply(screen, &page);
    if (result != EMP_OK) {
        return result;
    }
    if (emp_label_create(screen, &(emp_label_desc_t){.text = "New contact", .variant = EMP_LABEL_TITLE}) == NULL) {
        return emp_last_error();
    }
    form.name = add_input(screen, "Name", "Ada Lovelace");
    if (form.name == NULL) {
        return emp_last_error();
    }
    form.email = add_input(screen, "Email", "ada@example.com");
    if (form.email == NULL || emp_button_create(screen, &(emp_button_desc_t){.text = "Save", .on_click = click_save}) == NULL) {
        return emp_last_error();
    }
    const emp_label_desc_t message = {.text = "Not saved yet.", .variant = EMP_LABEL_MUTED, .style = &full_width};
    form.message = emp_label_create(screen, &message);
    return form.message != NULL ? EMP_OK : emp_last_error();
}
