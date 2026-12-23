/* The descriptor of a button: defaults, copies, styles, text, size and errors. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stdio.h>
#include <string.h>

static char last_warning[EMP_LOG_MESSAGE_MAX];
static char last_error[EMP_LOG_MESSAGE_MAX];

static void record(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level == EMP_LOG_WARNING) {
        (void)snprintf(last_warning, sizeof(last_warning), "%s", message);
    } else if (level == EMP_LOG_ERROR) {
        (void)snprintf(last_error, sizeof(last_error), "%s", message);
    }
}

static lv_obj_t *add_button(const emp_button_desc_t *desc)
{
    lv_obj_t *button = emp_button_create(emp_test_screen(), desc);
    emp_check(button != NULL, "the app creates a button");
    return button;
}

/* Changes a state and waits until the colors have their final values. */
static void set_state(lv_obj_t *button, lv_state_t state, bool active)
{
    lv_obj_set_state(button, state, active);
    emp_check(emp_test_run(1000) == EMP_OK, "the app shows the state");
}

static uint32_t rgb_of_token(emp_color_t color)
{
    lv_color32_t value = {0};
    emp_check(emp_color_resolve(color, &value) == EMP_OK, "the color has a value");
    return (uint32_t)value.red << 16U | (uint32_t)value.green << 8U | value.blue;
}

static bool has_background(const lv_obj_t *button, emp_color_t color)
{
    const lv_color_t value = lv_obj_get_style_bg_color(button, LV_PART_MAIN);
    return ((uint32_t)value.red << 16U | (uint32_t)value.green << 8U | value.blue) == rgb_of_token(color);
}

/* Returns an empty text for a button without a text. */
static const char *text_of(const lv_obj_t *button)
{
    const lv_obj_t *label = lv_obj_get_child_by_type(button, 0, &lv_label_class);
    return label != NULL ? lv_label_get_text(label) : "";
}

/* --- Create --- */

static void check_defaults(void)
{
    lv_obj_t *button = add_button(NULL);
    emp_check(has_background(button, (emp_color_t)EMP_PRIMARY), "a button without a descriptor is a primary button");
    emp_check(lv_obj_get_child_count(button) == 0U, "a button without a text has no children");
    emp_check(emp_test_click(button) == EMP_OK, "a click on a button without a callback has no effect");
    lv_obj_delete(button);

    /* The theme of LVGL gives its widgets a shadow, a border and an outline. */
    emp_check(emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Plain"}) != NULL &&
                  lv_obj_get_style_shadow_width(lv_obj_get_child(emp_test_screen(), 0), LV_PART_MAIN) == 0,
              "a button has no style of the LVGL theme");
    lv_obj_clean(emp_test_screen());
}

static void check_copies(void)
{
    char text[] = "Save";
    char name[] = "Save the plan";
    emp_style_t style = {.radius = EMP_RADIUS_NONE};
    lv_obj_t *button = add_button(&(emp_button_desc_t){.text = text, .accessible_name = name, .style = &style});
    (void)memset(text, 'x', sizeof(text) - 1U);
    (void)memset(name, 'x', sizeof(name) - 1U);
    style.radius = (emp_radius_t)EMP_RADIUS_FULL;
    emp_check(strcmp(text_of(button), "Save") == 0 &&
                  strcmp(emp_accessibility_name(button), "Save the plan") == 0 &&
                  lv_obj_get_style_radius(button, LV_PART_MAIN) == 0,
              "the button copies the texts and the style");
    lv_obj_delete(button);
}

static void check_errors(void)
{
    static const emp_style_t wrong = {.name = "wrong", .pad = -1};
    lv_obj_t *screen = emp_test_screen();
    const uint32_t child_count = lv_obj_get_child_count(screen);
    emp_check(emp_button_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_INVALID_ARGUMENT,
              "a button needs a parent");
    emp_check(emp_button_create(screen, &(emp_button_desc_t){.variant = (emp_button_variant_t)5}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT && strstr(last_error, "variant") != NULL,
              "a wrong variant is an error, and the log names the field");
    emp_check(emp_button_create(screen, &(emp_button_desc_t){.size = (emp_size_t)3}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT && strstr(last_error, "size") != NULL,
              "a wrong size is an error, and the log names the field");
    emp_check(emp_button_create(screen, &(emp_button_desc_t){.style = &wrong}) == NULL &&
                  emp_last_error() == EMP_ERROR_INVALID_ARGUMENT && strstr(last_error, "wrong") != NULL,
              "a wrong style is an error, and the log names the style");
    emp_check(lv_obj_get_child_count(screen) == child_count, "after an error, there is no new widget");
}

static void check_names(void)
{
    last_warning[0] = '\0';
    lv_obj_t *button = add_button(&(emp_button_desc_t){.text = "Save"});
    emp_check(last_warning[0] == '\0' && emp_accessibility_role(button) == EMP_ROLE_BUTTON &&
                  strcmp(emp_accessibility_name(button), "Save") == 0,
              "the name of a button is its text");
    emp_check(emp_button_set_text(button, "Saved") == EMP_OK && strcmp(emp_accessibility_name(button), "Saved") == 0,
              "the name follows the text");
    emp_check(emp_accessibility_set(button, EMP_ROLE_BUTTON, "Store") == EMP_OK &&
                  emp_button_set_text(button, "Save") == EMP_OK &&
                  strcmp(emp_accessibility_name(button), "Store") == 0,
              "a name of the app does not follow the text");
    lv_obj_delete(button);

    button = add_button(&(emp_button_desc_t){.accessible_name = "Close"});
    emp_check(last_warning[0] == '\0' && strcmp(emp_accessibility_name(button), "Close") == 0,
              "a button without a text can have a name");
    lv_obj_delete(button);
    button = add_button(&(emp_button_desc_t){.text = ""});
    emp_check(strstr(last_warning, "accessible_name") != NULL, "a button without a name is a warning");
    lv_obj_delete(button);
}

/* --- Styles --- */

static void check_style_order(void)
{
    /* docs/using-components.md has this example: a color in all states. */
    static const emp_style_t base_only = {.bg = EMP_GREEN_600};
    static const emp_style_t all_states = {
        .bg = EMP_GREEN_600,
        .hover = {.bg = EMP_GREEN_700},
        .pressed = {.bg = EMP_GREEN_800},
        .disabled = {.bg = EMP_GREEN_300},
    };
    lv_obj_t *button = add_button(&(emp_button_desc_t){.text = "Go", .style = &base_only});
    emp_check(has_background(button, (emp_color_t)EMP_GREEN_600), "the style of the app replaces the component style");
    set_state(button, LV_STATE_HOVERED, true);
    emp_check(!has_background(button, (emp_color_t)EMP_GREEN_600),
              "the hover color of the component is stronger than the base color of the app");
    lv_obj_delete(button);

    button = add_button(&(emp_button_desc_t){.text = "Go", .style = &all_states});
    set_state(button, LV_STATE_HOVERED, true);
    emp_check(has_background(button, (emp_color_t)EMP_GREEN_700), "the app can change the hover color");
    set_state(button, LV_STATE_PRESSED, true);
    emp_check(has_background(button, (emp_color_t)EMP_GREEN_800), "the app can change the pressed color");
    set_state(button, LV_STATE_PRESSED, false);
    set_state(button, LV_STATE_DISABLED, true);
    emp_check(has_background(button, (emp_color_t)EMP_GREEN_300), "the app can change the disabled color");
    lv_obj_delete(button);
}

static void check_disabled_hover(void)
{
    lv_obj_t *button = add_button(&(emp_button_desc_t){.text = "Send", .disabled = true});
    emp_check(lv_obj_has_state(button, LV_STATE_DISABLED), "the descriptor disables the button");
    const lv_opa_t opacity = lv_obj_get_style_bg_opa(button, LV_PART_MAIN);
    set_state(button, LV_STATE_HOVERED, true);
    emp_check(has_background(button, (emp_color_t)EMP_PRIMARY) && opacity < LV_OPA_COVER &&
                  lv_obj_get_style_bg_opa(button, LV_PART_MAIN) == opacity,
              "a disabled button looks the same below the mouse");
    lv_obj_delete(button);
}

/* --- Text --- */

static void check_text(void)
{
    lv_obj_t *button = add_button(&(emp_button_desc_t){.text = "Gr\xC3\xBC\xC3\x9F"});
    emp_check(strcmp(text_of(button), "Gr\xC3\xBC\xC3\x9F") == 0, "the text can have all characters");
    emp_check(emp_button_set_text(button, NULL) == EMP_OK && lv_obj_get_child_count(button) == 0U,
              "a button can lose its text");
    emp_check(emp_button_set_text(button, "Back") == EMP_OK && strcmp(text_of(button), "Back") == 0,
              "a button without a text can get one");
    emp_check(emp_button_set_text(button, text_of(button)) == EMP_OK && strcmp(text_of(button), "Back") == 0 &&
                  emp_button_set_text(button, emp_accessibility_name(button)) == EMP_OK &&
                  strcmp(emp_accessibility_name(button), "Back") == 0,
              "the new text can be the old one");
    emp_check(emp_button_set_text(button, text_of(button) + 1) == EMP_OK && strcmp(text_of(button), "ack") == 0 &&
                  strcmp(emp_accessibility_name(button), "ack") == 0,
              "the new text can be a part of the old one");
    lv_obj_clean(button);
    emp_check(emp_button_set_text(button, "New") == EMP_OK && strcmp(text_of(button), "New") == 0,
              "the app can delete the children of a button");

    lv_obj_t *plain = lv_button_create(emp_test_screen());
    emp_check(emp_button_set_text(plain, "x") == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_button_set_text(NULL, "x") == EMP_ERROR_INVALID_ARGUMENT,
              "a different widget is an error");
    lv_obj_delete(plain);
    lv_obj_delete(button);
}

/* --- Size --- */

static bool has_size(lv_obj_t *button, int32_t width, int32_t height)
{
    lv_obj_update_layout(button);
    return lv_obj_get_width(button) == width && lv_obj_get_height(button) == height;
}

/* WCAG 2.2, success criterion 2.5.8: a target has a minimum of 24 by 24 logical pixels. */
static void check_sizes(void)
{
    static const emp_style_t tiny = {.w = 1, .h = 1, .pad = EMP_ZERO, .min_w = EMP_ZERO, .min_h = EMP_ZERO};
    static const emp_style_t flat = {.h = 2, .pad = EMP_ZERO, .text_size = EMP_TEXT_XS};
    static const struct {
        emp_size_t size;
        int32_t height;
    } sizes[] = {{EMP_SIZE_SM, 32}, {EMP_SIZE_MD, 36}, {EMP_SIZE_LG, 44}};
    int32_t old_width = 0;
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        lv_obj_t *empty = add_button(&(emp_button_desc_t){.accessible_name = "Empty", .size = sizes[i].size});
        emp_check(has_size(empty, sizes[i].height, sizes[i].height), "a button without a text is a square");
        lv_obj_t *button = add_button(&(emp_button_desc_t){.text = "Button", .size = sizes[i].size});
        lv_obj_update_layout(button);
        emp_check(lv_obj_get_height(button) == sizes[i].height && lv_obj_get_width(button) > old_width,
                  "each size has its height, and a larger size is wider");
        old_width = lv_obj_get_width(button);
        lv_obj_t *low = add_button(&(emp_button_desc_t){.text = "i", .size = sizes[i].size, .style = &flat});
        lv_obj_update_layout(low);
        emp_check(lv_obj_get_height(low) == 24, "a height of the app cannot make the target too small by mistake");
        lv_obj_t *forced = add_button(&(emp_button_desc_t){.text = "i", .size = sizes[i].size, .style = &tiny});
        emp_check(has_size(forced, 4, 4), "an app that removes the minimum gets its own size");
        lv_obj_clean(emp_test_screen());
    }

    lv_obj_t *button = add_button(&(emp_button_desc_t){.accessible_name = "Empty", .size = EMP_SIZE_SM});
    emp_check(emp_test_set_scale(1.5f) == EMP_OK && has_size(button, 48, 48), "the size follows the display scale");
    emp_check(emp_test_set_scale(1.0f) == EMP_OK, "the display scale is 1 again");
    lv_obj_delete(button);
}

static void check_content(void)
{
    lv_obj_t *button = add_button(&(emp_button_desc_t){.text = "Save"});
    lv_obj_update_layout(button);
    const int32_t old_width = lv_obj_get_width(button);
    lv_area_t outside;
    lv_area_t text;
    lv_obj_get_coords(button, &outside);
    lv_obj_get_coords(lv_obj_get_child(button, 0), &text);
    emp_check(text.x1 - outside.x1 == 16 && outside.x2 - text.x2 == 16, "the text has 16 pixels of space at each side");
    emp_check(emp_button_set_text(button, "Save all") == EMP_OK, "the app changes the text");
    lv_obj_update_layout(button);
    emp_check(lv_obj_get_width(button) > old_width, "the button grows with its text");

    const int32_t text_width = lv_obj_get_width(button);
    lv_obj_t *icon = lv_obj_create(button);
    lv_obj_remove_style_all(icon);
    lv_obj_set_size(icon, 16, 16);
    lv_obj_update_layout(button);
    emp_check(lv_obj_get_width(button) == text_width + 16 + 8, "a child of the app is beside the text");
    lv_obj_delete(button);
}

int main(void)
{
    emp_check(emp_button_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_NOT_STARTED,
              "a button needs a running app");
    emp_log_set(record, NULL);
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 240}) == EMP_OK, "the test app starts");
    check_defaults();
    check_copies();
    check_errors();
    check_names();
    check_style_order();
    check_disabled_hover();
    check_text();
    check_sizes();
    check_content();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_check(emp_button_set_text(NULL, "x") == EMP_ERROR_NOT_STARTED, "a set function needs a running app");
    return emp_check_exit_code();
}
