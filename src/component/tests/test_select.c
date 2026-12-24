/* A select is created, reports errors, copies its texts, and the app reads and changes its value. */

#include "select_app.h"

#include <stdio.h>
#include <string.h>

static uint32_t warnings;

static void count_warnings(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    (void)message;
    warnings += level == EMP_LOG_WARNING ? 1U : 0U;
}

/* The visible text is the name, if the select has no accessible_name. */
static bool shows(const lv_obj_t *select, const char *text)
{
    return strcmp(emp_accessibility_name(select), text) == 0;
}

static void check_value(void)
{
    static const char *const items[] = {"Low", "Medium", "High"};
    lv_obj_t *select = emp_select_create(emp_test_screen(), &(emp_select_desc_t){.items = items, .item_count = 3});
    emp_check(select != NULL && emp_select_selected(select) == 0U && shows(select, "Low"), "the first item is selected");
    emp_check(emp_accessibility_role(select) == EMP_ROLE_SELECT, "the role is select");
    emp_check(emp_select_set_selected(select, 2) == EMP_OK && emp_select_selected(select) == 2U && shows(select, "High"),
              "the app selects an item");
    emp_check(emp_select_set_selected(select, 3) == EMP_ERROR_INVALID_ARGUMENT && emp_select_selected(select) == 2U,
              "a wrong index changes nothing");
    emp_check(emp_select_set_selected(select, EMP_NO_INDEX) == EMP_OK && emp_select_selected(select) == EMP_NO_INDEX &&
                  shows(select, ""),
              "the app removes the selection");
    emp_check(emp_test_run(0) == EMP_OK && lv_obj_get_height(select) == SELECT_HEIGHT, "an empty select has the full height");
    emp_check(emp_select_set_selected(select, 1) == EMP_OK && shows(select, "Medium"), "the text returns");
    lv_obj_delete(select);
}

static void check_placeholder(void)
{
    static const char *const items[] = {"Low", "High"};
    lv_obj_t *select = emp_select_create(
        emp_test_screen(),
        &(emp_select_desc_t){.items = items, .item_count = 2, .selected = 1, .placeholder = "Level", .size = EMP_SIZE_SM});
    emp_check(select != NULL && emp_select_selected(select) == EMP_NO_INDEX && shows(select, "Level"),
              "a select with a placeholder has no item at the start");
    emp_check(emp_select_set_selected(select, 1) == EMP_OK && shows(select, "High") &&
                  emp_select_set_selected(select, EMP_NO_INDEX) == EMP_OK && shows(select, "Level"),
              "the placeholder returns without a selection");
    lv_obj_delete(select);
}

static void check_errors(void)
{
    static const char *const items[] = {"Low", "High"};
    lv_obj_t *screen = emp_test_screen();
    const uint32_t count = lv_obj_get_child_count(screen);
    static const struct {
        emp_select_desc_t desc;
        emp_result_t result;
    } wrong[] = {
        {{.items = items, .item_count = 2, .selected = 2}, EMP_ERROR_INVALID_ARGUMENT},
        {{.items = items, .item_count = 2, .size = (emp_size_t)3}, EMP_ERROR_INVALID_ARGUMENT},
        {{.item_count = 2}, EMP_ERROR_INVALID_ARGUMENT},
        {{.items = items, .item_count = EMP_SELECT_ITEMS_MAX + 1}, EMP_ERROR_LIMIT_REACHED},
    };
    for (size_t i = 0; i < sizeof(wrong) / sizeof(wrong[0]); i++) {
        emp_check(emp_select_create(screen, &wrong[i].desc) == NULL && emp_last_error() == wrong[i].result,
                  "a wrong descriptor is an error");
    }
    emp_check(emp_select_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a select needs a parent");
    emp_check(lv_obj_get_child_count(screen) == count, "an error makes no widget");
    lv_obj_t *button = emp_button_create(screen, &(emp_button_desc_t){.text = "Button"});
    emp_check(emp_select_set_selected(button, 0) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_select_selected(button) == EMP_NO_INDEX,
              "a button is not a select");
    lv_obj_delete(button);
}

/* The app changes its own texts after the call. */
static void check_copy(void)
{
    char first[] = "One\nline";
    char second[] = "Two";
    char placeholder[] = "Number";
    const char *items[] = {first, NULL, second, NULL};
    warnings = 0;
    lv_obj_t *select = emp_select_create(emp_test_screen(), &(emp_select_desc_t){.items = items,
                                                                                 .item_count = 4,
                                                                                 .placeholder = placeholder});
    emp_check(select != NULL && warnings == 1U, "texts that are NULL give one warning");
    first[0] = 'X';
    second[0] = 'X';
    placeholder[0] = 'X';
    items[2] = NULL;
    emp_check(emp_select_set_selected(select, 0) == EMP_OK && shows(select, "One line"), "an item has one line");
    emp_check(emp_select_set_selected(select, 1) == EMP_OK && shows(select, ""), "a text that is NULL is empty");
    emp_check(emp_select_set_selected(select, 2) == EMP_OK && shows(select, "Two"), "the select copied the items");
    emp_check(emp_select_set_selected(select, EMP_NO_INDEX) == EMP_OK && shows(select, "Number"),
              "the select copied the placeholder");
    lv_obj_delete(select);
}

/* The descriptor with all values 0 has no items. */
static void check_empty(void)
{
    lv_obj_t *select = emp_select_create(emp_test_screen(), NULL);
    emp_check(select != NULL && emp_select_selected(select) == EMP_NO_INDEX, "a select without items has no selection");
    emp_check(emp_test_run(0) == EMP_OK && emp_test_click(select) == EMP_OK && select_app_list() == NULL,
              "a select without items does not open");
    emp_check(emp_select_set_selected(select, 0) == EMP_ERROR_INVALID_ARGUMENT, "it has no first item");
    lv_obj_delete(select);
}

/* An app can delete the children of each widget. */
static void check_clean(void)
{
    select_app_t app = {0};
    lv_obj_t *select = select_app_add(emp_test_screen(), &app, 1);
    emp_check(emp_test_click(select) == EMP_OK && select_app_list() != NULL, "the list opens");
    lv_obj_clean(select);
    emp_check(emp_test_run(20) == EMP_OK && emp_select_set_selected(select, 2) == EMP_OK, "the select works without parts");
    emp_check(emp_test_click(select) == EMP_OK && emp_test_run(20) == EMP_OK, "the user clicks the select again");
    if (select_app_list() == NULL) {
        emp_check(emp_test_click(select) == EMP_OK, "the list was open, thus the first click closed it");
    }
    select_app_click("Berlin");
    emp_check(app.changes == 1U && emp_select_selected(select) == 1U, "the user can still select an item");
    lv_obj_delete(select);
}

/* --- Many items --- */

enum { MANY = 10000 };

static void check_many(void)
{
    static char texts[MANY][16];
    static const char *items[MANY];
    for (size_t i = 0; i < MANY; i++) {
        (void)snprintf(texts[i], sizeof(texts[i]), "Item %u", (unsigned int)i);
        items[i] = texts[i];
    }
    lv_obj_t *select = emp_select_create(emp_test_screen(),
                                         &(emp_select_desc_t){.items = items, .item_count = MANY, .selected = 5000});
    emp_check(select != NULL && emp_test_run(0) == EMP_OK && emp_test_click(select) == EMP_OK, "a long list opens");
    emp_check(select_app_active("Item 5000") && select_app_marked("Item 5000"), "the selected item is visible");
    emp_check(lv_obj_get_child_count(select_app_body()) <= 12U, "only the visible items have widgets");
    select_app_key(LV_KEY_END);
    emp_check(select_app_active("Item 9999") && emp_test_run(0) == EMP_OK, "the user goes to the last item");
    const uint64_t allocations = emp_test_own_allocation_count();
    for (int i = 0; i < 50; i++) {
        select_app_key(EMP_KEY_PAGE_UP);
        emp_check(emp_test_run(10) == EMP_OK, "the list scrolls");
    }
    emp_check(emp_test_own_allocation_count() == allocations, "Empennage allocates nothing while the list scrolls");
    emp_check(select_app_active("Item 9499"), "a page has 10 items");
    select_app_key(LV_KEY_HOME);
    emp_check(select_app_active("Item 0"), "the user goes to the first item");
    const uint32_t frames = emp_test_frame_count();
    emp_check(emp_test_run(1000) == EMP_OK && emp_test_frame_count() <= frames + 1U, "an idle list draws no frames");
    const uint64_t idle = emp_test_allocation_count();
    emp_check(emp_test_run(1000) == EMP_OK && emp_test_allocation_count() == idle, "an idle list allocates nothing");
    lv_obj_delete(select);
}

/* The content of the longest list must stay below the largest coordinate of LVGL, also with the largest rows. */
static void check_limit(void)
{
    static const char *items[EMP_SELECT_ITEMS_MAX];
    for (size_t i = 0; i < EMP_SELECT_ITEMS_MAX; i++) {
        items[i] = "Item";
    }
    items[EMP_SELECT_ITEMS_MAX - 1] = "Last";
    emp_check(emp_test_resize(100, 100) == EMP_OK && emp_test_set_scale(8) == EMP_OK, "the display scale is large");
    lv_obj_t *select = emp_select_create(emp_test_screen(), &(emp_select_desc_t){.items = items,
                                                                                 .item_count = EMP_SELECT_ITEMS_MAX,
                                                                                 .size = EMP_SIZE_LG});
    emp_check(select != NULL && emp_test_run(0) == EMP_OK && emp_test_click(select) == EMP_OK, "the longest list opens");
    select_app_key(LV_KEY_END);
    emp_check(emp_test_run(0) == EMP_OK && select_app_active("Last"), "the user goes to the last item");
    select_app_click("Last");
    emp_check(emp_select_selected(select) == EMP_SELECT_ITEMS_MAX - 1, "the user selects the last item");
    lv_obj_delete(select);
}

int main(void)
{
    const emp_test_desc_t desc = {.width = 400, .height = 500};
    emp_log_set(count_warnings, NULL);
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    check_value();
    check_placeholder();
    check_errors();
    check_copy();
    check_empty();
    check_clean();
    check_many();
    check_limit();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
