#include "select_app.h"

#include <string.h>

/* The order is not alphabetical, and some texts start with the same letters. */
const char *const select_cities[] = {
    "Hamburg", "Berlin",  "Hannover", "Bremen", "Bonn",    "Aachen",   "\xC3\x89vian",
    "Essen",   "New York", "Newark",  "Nice",   "Munich", "Dresden", "Zurich",
};

void select_app_change(lv_obj_t *select, uint32_t index, void *user_data)
{
    select_app_t *app = user_data;
    app->changes++;
    app->index = index;
    app->was_open = select_app_list() != NULL;
    emp_check(emp_select_selected(select) == index, "the select has the new item in on_change");
}

lv_obj_t *select_app_add(lv_obj_t *parent, select_app_t *app, uint32_t selected)
{
    static const emp_style_t style = {.w = 50};
    lv_obj_t *select = emp_select_create(parent, &(emp_select_desc_t){
                                                     .items = select_cities,
                                                     .item_count = SELECT_CITY_COUNT,
                                                     .selected = selected,
                                                     .on_change = select_app_change,
                                                     .style = &style,
                                                     .accessible_name = "City",
                                                     .user_data = app,
                                                 });
    emp_check(select != NULL && emp_test_run(0) == EMP_OK, "the app creates a select");
    return select;
}

lv_obj_t *select_app_list(void)
{
    const lv_obj_t *layer = lv_display_get_layer_top(lv_obj_get_display(emp_test_screen()));
    const lv_obj_t *overlay = lv_obj_get_child(layer, -1);
    /* A dialog can be open also. */
    return overlay != NULL && emp_accessibility_role(overlay) == EMP_ROLE_NONE ? lv_obj_get_child(overlay, 0) : NULL;
}

lv_obj_t *select_app_body(void)
{
    const lv_obj_t *list = select_app_list();
    return list != NULL ? lv_obj_get_child(list, 0) : NULL;
}

lv_obj_t *select_app_row(const char *text)
{
    const lv_obj_t *body = select_app_body();
    const uint32_t count = body != NULL ? lv_obj_get_child_count(body) : 0U;
    for (uint32_t i = 0; i < count; i++) {
        lv_obj_t *row = lv_obj_get_child(body, (int32_t)i);
        if (!lv_obj_is_hidden(row) && strcmp(lv_label_get_text(lv_obj_get_child(row, 1)), text) == 0) {
            return row;
        }
    }
    return NULL;
}

bool select_app_active(const char *text)
{
    const lv_obj_t *row = select_app_row(text);
    if (row == NULL || !lv_obj_has_state(row, LV_STATE_FOCUS_KEY)) {
        return false;
    }
    lv_area_t place;
    lv_area_t body;
    lv_obj_update_layout(row);
    lv_obj_get_coords(row, &place);
    lv_obj_get_coords(select_app_body(), &body);
    return place.y1 >= body.y1 && place.y2 <= body.y2;
}

bool select_app_marked(const char *text)
{
    const lv_obj_t *body = select_app_body();
    const lv_obj_t *expected = text != NULL ? select_app_row(text) : NULL;
    const uint32_t count = body != NULL ? lv_obj_get_child_count(body) : 0U;
    for (uint32_t i = 0; i < count; i++) {
        const lv_obj_t *row = lv_obj_get_child(body, (int32_t)i);
        const bool has_mark = lv_label_get_text(lv_obj_get_child(row, 0))[0] != '\0';
        if (!lv_obj_is_hidden(row) && has_mark != (row == expected)) {
            return false;
        }
    }
    return count > 0U && (text == NULL || expected != NULL);
}

void select_app_click(const char *text)
{
    emp_check(emp_test_run(0) == EMP_OK && emp_test_click(select_app_row(text)) == EMP_OK, "the user clicks an item");
}

void select_app_key(uint32_t key)
{
    emp_check(emp_test_key(key, 0) == EMP_OK, "the user presses a key");
}

void select_app_type(const char *text)
{
    emp_check(emp_test_text(text) == EMP_OK, "the user types");
}
