#include "toggle_checks.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static const toggle_api_t *api;
static char last_warning[EMP_LOG_MESSAGE_MAX];

static void record(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level == EMP_LOG_WARNING) {
        (void)snprintf(last_warning, sizeof(last_warning), "%s", message);
    }
}

static lv_obj_t *add(const toggle_desc_t *desc)
{
    lv_obj_t *toggle = api->create(emp_test_screen(), desc);
    emp_check(toggle != NULL, "the app creates the component");
    return toggle;
}

static void count_change(lv_obj_t *toggle, bool on, void *user_data)
{
    (void)toggle;
    (void)on;
    unsigned int *changes = user_data;
    (*changes)++;
}

static void check_values(void)
{
    lv_obj_t *toggle = add(NULL);
    emp_check(!api->is_on(toggle), "the default is off");
    emp_check(emp_test_click(toggle) == EMP_OK && api->is_on(toggle), "a component without a callback also changes");
    lv_obj_delete(toggle);

    unsigned int changes = 0;
    toggle = add(&(toggle_desc_t){.on = true, .on_change = count_change, .user_data = &changes});
    emp_check(api->is_on(toggle), "the descriptor can start with on");
    emp_check(api->set(toggle, false) == EMP_OK && !api->is_on(toggle) && api->set(toggle, true) == EMP_OK &&
                  api->set(toggle, true) == EMP_OK && api->is_on(toggle),
              "the set function changes the value");
    emp_check(changes == 0U, "the set function does not call the callback");
    lv_obj_clean(toggle);
    emp_check(api->set(toggle, false) == EMP_OK && !api->is_on(toggle) && emp_test_click(toggle) == EMP_OK &&
                  api->is_on(toggle) && changes == 1U,
              "the value also works after the app deletes the children");
    lv_obj_delete(toggle);
}

static void check_names(void)
{
    char text[] = "Autopilot";
    last_warning[0] = '\0';
    lv_obj_t *toggle = add(&(toggle_desc_t){.text = text});
    (void)memset(text, 'x', sizeof(text) - 1U);
    emp_check(last_warning[0] == '\0' && emp_accessibility_role(toggle) == api->role &&
                  strcmp(emp_accessibility_name(toggle), "Autopilot") == 0,
              "the component has its role, and its name is the text");
    lv_obj_delete(toggle);
    toggle = add(&(toggle_desc_t){.text = "AP", .accessible_name = "Autopilot"});
    emp_check(strcmp(emp_accessibility_name(toggle), "Autopilot") == 0, "the app can set the name");
    lv_obj_delete(toggle);
    toggle = add(NULL);
    emp_check(strstr(last_warning, "accessible_name") != NULL, "a component without a name is a warning");
    lv_obj_delete(toggle);
}

static void check_sizes(void)
{
    static const emp_size_t sizes[] = {EMP_SIZE_SM, EMP_SIZE_MD, EMP_SIZE_LG};
    int32_t last_width = 0;
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        lv_obj_t *bare = add(&(toggle_desc_t){.size = sizes[i], .accessible_name = "Autopilot"});
        lv_obj_t *toggle = add(&(toggle_desc_t){.size = sizes[i], .text = "Autopilot"});
        emp_check(emp_test_run(0) == EMP_OK && lv_obj_get_width(bare) >= 24 && lv_obj_get_height(bare) >= 24,
                  "each size has the smallest target or more");
        emp_check(lv_obj_get_width(toggle) > last_width, "each size is wider than the last one");
        last_width = lv_obj_get_width(toggle);
        emp_check(api->set(toggle, true) == EMP_OK && emp_test_run(0) == EMP_OK &&
                      lv_obj_get_width(toggle) == last_width,
                  "the value does not change the size");
        lv_obj_delete(bare);
        lv_obj_delete(toggle);
    }
}

static void check_errors(void)
{
    static const emp_style_t wrong = {.name = "wrong", .pad = -1};
    lv_obj_t *screen = emp_test_screen();
    emp_check(api->create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "the component needs a parent");
    emp_check(api->create(screen, &(toggle_desc_t){.size = (emp_size_t)3}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a wrong size is an error");
    emp_check(api->create(screen, &(toggle_desc_t){.style = &wrong}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a wrong style is an error");
    emp_check(lv_obj_get_child_count(screen) == 0U, "after an error, there is no new widget");

    lv_obj_t *button = emp_button_create(screen, &(emp_button_desc_t){.text = "Button"});
    emp_check(api->set(button, true) == EMP_ERROR_INVALID_ARGUMENT && !api->is_on(button) &&
                  api->set(NULL, true) == EMP_ERROR_INVALID_ARGUMENT && !api->is_on(NULL),
              "a different widget is an error");
    lv_obj_delete(button);
}

/* The image has the display scale 2, thus it also proves that all parts follow the scale. */
static void check_changed_image(void)
{
    lv_obj_t *first = add(&(toggle_desc_t){.text = "Now on"});
    lv_obj_t *second = add(&(toggle_desc_t){.text = "Now off", .on = true});
    lv_obj_set_pos(first, 20, 20);
    lv_obj_set_pos(second, 20, 100);
    emp_check(emp_test_set_scale(2) == EMP_OK && emp_test_run(1000) == EMP_OK, "the app shows both values");
    emp_check(emp_test_click(first) == EMP_OK && emp_test_click(second) == EMP_OK && api->is_on(first) &&
                  !api->is_on(second),
              "the user changes both values");
    emp_check(emp_test_mouse_move(150, 90) == EMP_OK && emp_test_run(1000) == EMP_OK, "the mouse leaves");
    emp_check_image(api->image);
}

void check_toggle(const toggle_api_t *used_api)
{
    api = used_api;
    emp_log_set(record, NULL);
    const emp_test_desc_t desc = {.width = 160, .height = 100};
    emp_check(emp_test_start(&desc) == EMP_OK, "the test app starts");
    check_values();
    check_names();
    check_sizes();
    check_errors();
    check_changed_image();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
}
