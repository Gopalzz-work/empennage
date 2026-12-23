#include "dialog_tools.h"

#include <stddef.h>
#include <string.h>

typedef struct search {
    const char *text;
    bool labels;
    lv_obj_t *found;
} search_t;

uint32_t open_dialogs(void)
{
    return lv_obj_get_child_count(lv_display_get_layer_top(lv_obj_get_display(emp_test_screen())));
}

lv_obj_t *panel_of(const lv_obj_t *dialog)
{
    return lv_obj_get_child(dialog, 0);
}

static lv_obj_tree_walk_res_t compare(lv_obj_t *widget, void *user_data)
{
    search_t *search = user_data;
    const bool is_label = lv_obj_check_type(widget, &lv_label_class);
    const char *text = search->labels ? (is_label ? lv_label_get_text(widget) : "") : emp_accessibility_name(widget);
    if (strcmp(text, search->text) != 0) {
        return LV_OBJ_TREE_WALK_NEXT;
    }
    search->found = widget;
    return LV_OBJ_TREE_WALK_END;
}

lv_obj_t *find_component(lv_obj_t *root, const char *name)
{
    search_t search = {.text = name};
    lv_obj_tree_walk(root, compare, &search);
    return search.found;
}

lv_obj_t *find_label(lv_obj_t *root, const char *text)
{
    search_t search = {.text = text, .labels = true};
    lv_obj_tree_walk(root, compare, &search);
    return search.found;
}

void click_dialog_button(lv_obj_t *dialog, const char *text)
{
    lv_obj_t *button = find_component(panel_of(dialog), text);
    emp_check(button != NULL, "the dialog has the button");
    emp_check(button != NULL && emp_test_run(0) == EMP_OK && emp_test_click(button) == EMP_OK,
              "the user clicks a button of the dialog");
}

void click_at(float x, float y)
{
    emp_check(emp_test_run(0) == EMP_OK && emp_test_mouse_move(x, y) == EMP_OK &&
                  emp_test_mouse_button(true) == EMP_OK && emp_test_mouse_button(false) == EMP_OK,
              "the user clicks with the mouse");
}

void press(uint32_t key, uint32_t modifiers)
{
    emp_check(emp_test_key(key, modifiers) == EMP_OK, "the user presses a key");
}
