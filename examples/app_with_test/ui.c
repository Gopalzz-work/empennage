#include "ui.h"

static const emp_style_t page = {.flow = EMP_COLUMN, .items = EMP_CENTER, .justify = EMP_CENTER, .gap = 4};

static void save(lv_obj_t *button, void *user_data)
{
    lv_obj_t *label = user_data;
    (void)button;
    (void)emp_label_set_text(label, "Saved"); /* The log has the reason of an error. */
}

emp_result_t create_ui(lv_obj_t *screen)
{
    const emp_result_t result = emp_style_apply(screen, &page);
    if (result != EMP_OK) {
        return result;
    }
    lv_obj_t *label = emp_label_create(screen, &(emp_label_desc_t){.text = "Not saved"});
    if (label == NULL) {
        return emp_last_error();
    }
    const emp_button_desc_t button = {.text = "Save", .on_click = save, .user_data = label};
    return emp_button_create(screen, &button) != NULL ? EMP_OK : emp_last_error();
}
