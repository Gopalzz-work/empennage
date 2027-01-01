/* The descriptor of a dialog: texts, buttons, content, names, size, style, theme and errors. */

#include "dialog_tools.h"

#include <stdio.h>
#include <string.h>

static const emp_dialog_button_t two_buttons[] = {
    {.text = "Cancel", .variant = EMP_BUTTON_OUTLINE},
    {.text = "Save", .variant = EMP_BUTTON_PRIMARY},
};

static char last_error[EMP_LOG_MESSAGE_MAX];
static unsigned int warnings;

static void record(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    warnings += level == EMP_LOG_WARNING ? 1U : 0U;
    if (level == EMP_LOG_ERROR) {
        (void)snprintf(last_error, sizeof(last_error), "%s", message);
    }
}

static lv_obj_t *open_dialog(const emp_dialog_desc_t *desc)
{
    lv_obj_t *dialog = emp_dialog_create(emp_test_screen(), desc);
    emp_check(dialog != NULL && emp_test_run(0) == EMP_OK && open_dialogs() == 1U, "the dialog opens immediately");
    return dialog;
}

static void close_dialog(lv_obj_t *dialog)
{
    emp_check(emp_dialog_close(dialog) == EMP_OK && open_dialogs() == 0U, "the app closes the dialog");
}

/* --- Texts and content --- */

static void check_texts(void)
{
    char title[] = "Save the plan?";
    char text[] = "The old plan is lost.";
    char button[] = "Save";
    const emp_dialog_button_t buttons[] = {{.text = button, .variant = EMP_BUTTON_PRIMARY}};
    lv_obj_t *dialog = open_dialog(&(emp_dialog_desc_t){
        .title = title, .text = text, .buttons = buttons, .button_count = 1});
    (void)memset(title, 'x', sizeof(title) - 1U);
    (void)memset(text, 'x', sizeof(text) - 1U);
    (void)memset(button, 'x', sizeof(button) - 1U);
    emp_check(find_label(dialog, "Save the plan?") != NULL && find_label(dialog, "The old plan is lost.") != NULL &&
                  find_component(panel_of(dialog), "Save") != NULL,
              "the dialog copies the title, the text and the buttons");
    emp_check(emp_accessibility_role(dialog) == EMP_ROLE_DIALOG &&
                  strcmp(emp_accessibility_name(dialog), "Save the plan?") == 0,
              "the name of the dialog is its title");
    close_dialog(dialog);

    dialog = open_dialog(&(emp_dialog_desc_t){.title = "Save?", .accessible_name = "Save the plan"});
    emp_check(strcmp(emp_accessibility_name(dialog), "Save the plan") == 0, "the app can set a different name");
    close_dialog(dialog);

    warnings = 0;
    dialog = open_dialog(NULL);
    emp_check(warnings == 1U, "a dialog without a name is a warning in the log");
    press(LV_KEY_ESC, 0);
    click_at(2, 2);
    emp_check(open_dialogs() == 1U, "a dialog without a descriptor stays open until the app closes it");
    close_dialog(dialog);
}

static void check_content(void)
{
    lv_obj_t *dialog =
        open_dialog(&(emp_dialog_desc_t){.title = "Name", .buttons = two_buttons, .button_count = 2});
    const int32_t empty_height = lv_obj_get_height(panel_of(dialog));
    lv_obj_t *content = emp_dialog_content(dialog);
    emp_check(content != NULL && emp_test_run(0) == EMP_OK && lv_obj_get_height(panel_of(dialog)) == empty_height,
              "an empty content area uses no space");
    static const emp_style_t box_style = {.w = EMP_FULL, .h = 10};
    lv_obj_t *box = lv_obj_create(content);
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, &box_style) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  lv_obj_get_height(panel_of(dialog)) == empty_height + 40 + 16,
              "the panel has the height of the content and one gap more");
    lv_area_t title;
    lv_area_t area;
    lv_area_t button;
    lv_obj_get_coords(find_label(dialog, "Name"), &title);
    lv_obj_get_coords(box, &area);
    lv_obj_get_coords(find_component(panel_of(dialog), "Save"), &button);
    emp_check(title.y2 < area.y1 && area.y2 < button.y1, "the content is between the text and the buttons");
    lv_obj_delete(box);
    emp_check(emp_test_run(0) == EMP_OK && lv_obj_get_height(panel_of(dialog)) == empty_height,
              "the space is free again after the content is deleted");
    lv_obj_delete(content);
    emp_check(emp_dialog_content(dialog) == NULL, "the app can delete the content area");
    close_dialog(dialog);
}

/* --- Geometry --- */

static bool is_in_center(const lv_obj_t *dialog, int32_t width, int32_t window_width, int32_t window_height)
{
    lv_area_t area;
    lv_obj_get_coords(panel_of(dialog), &area);
    const int32_t rest_x = area.x1 - (window_width - 1 - area.x2);
    const int32_t rest_y = area.y1 - (window_height - 1 - area.y2);
    return lv_area_get_width(&area) == width && rest_x >= -1 && rest_x <= 1 && rest_y >= -1 && rest_y <= 1;
}

static void check_sizes(void)
{
    static const int32_t widths[] = {[EMP_SIZE_SM] = 384, [EMP_SIZE_MD] = 512, [EMP_SIZE_LG] = 672};
    for (int size = 0; size < 3; size++) {
        lv_obj_t *dialog = open_dialog(&(emp_dialog_desc_t){.title = "Size", .size = (emp_size_t)size});
        emp_check(is_in_center(dialog, widths[size], 800, 600), "the panel has the width of its size, in the center");
        emp_check(lv_obj_get_width(dialog) == 800 && lv_obj_get_height(dialog) == 600, "the dialog covers the window");
        close_dialog(dialog);
    }
    lv_obj_t *dialog = open_dialog(&(emp_dialog_desc_t){.title = "Size"});
    emp_check(emp_test_resize(300, 200) == EMP_OK && emp_test_run(0) == EMP_OK && is_in_center(dialog, 268, 300, 200),
              "the panel follows the window and keeps a distance of 16 to its edges");
    emp_check(emp_test_resize(800, 600) == EMP_OK, "the window has its old size");
    close_dialog(dialog);

    static const emp_style_t style = {.max_w = 50, .radius = EMP_RADIUS_NONE};
    dialog = open_dialog(&(emp_dialog_desc_t){.title = "Size", .style = &style});
    emp_check(is_in_center(dialog, 200, 800, 600) && lv_obj_get_style_radius(panel_of(dialog), LV_PART_MAIN) == 0,
              "the style of the app changes the panel");
    close_dialog(dialog);
}

static void check_scroll(void)
{
    emp_check(emp_test_resize(320, 240) == EMP_OK, "the window is small");
    lv_obj_t *dialog =
        open_dialog(&(emp_dialog_desc_t){.title = "Long", .buttons = two_buttons, .button_count = 2});
    static const emp_style_t tall_style = {.w = EMP_FULL, .h = 100};
    lv_obj_t *box = lv_obj_create(emp_dialog_content(dialog));
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, &tall_style) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  lv_obj_get_height(panel_of(dialog)) == 240 - 32,
              "the panel is not higher than the window");
    const lv_obj_t *button = find_component(panel_of(dialog), "Save");
    emp_check(!lv_obj_is_visible(button), "the buttons are below the edge of the panel");
    emp_check(emp_test_mouse_move(160, 120) == EMP_OK && emp_test_mouse_wheel(-20) == EMP_OK &&
                  emp_test_run(0) == EMP_OK && lv_obj_is_visible(button),
              "the panel scrolls");
    close_dialog(dialog);
    emp_check(emp_test_resize(800, 600) == EMP_OK, "the window has its old size");
}

/* Opens a dialog in a small window. Its panel must scroll to show the content. */
static lv_obj_t *open_tall_dialog(uint32_t button_count)
{
    emp_check(emp_test_resize(320, 240) == EMP_OK, "the window is small");
    lv_obj_t *dialog =
        open_dialog(&(emp_dialog_desc_t){.title = "Long", .buttons = two_buttons, .button_count = button_count});
    static const emp_style_t tall_style = {.w = EMP_FULL, .h = 200};
    lv_obj_t *box = lv_obj_create(emp_dialog_content(dialog));
    lv_obj_remove_style_all(box);
    emp_check(emp_style_apply(box, &tall_style) == EMP_OK && emp_test_run(0) == EMP_OK, "the content is tall");
    return dialog;
}

/* Returns the change of the scroll position. */
static int32_t press_and_measure(lv_obj_t *panel, uint32_t key)
{
    const int32_t before = lv_obj_get_scroll_y(panel);
    press(key, 0);
    emp_check(emp_test_run(0) == EMP_OK, "the window draws");
    return lv_obj_get_scroll_y(panel) - before;
}

/* As in a web browser, an area that scrolls is a stop of Tab. */
static void check_keyboard_scroll(uint32_t button_count)
{
    lv_obj_t *dialog = open_tall_dialog(button_count);
    lv_obj_t *panel = panel_of(dialog);
    press(LV_KEY_NEXT, 0);
    emp_check(lv_obj_has_state(panel, LV_STATE_FOCUS_KEY), "Tab goes first to the panel, and it shows the focus ring");
    emp_check(press_and_measure(panel, LV_KEY_DOWN) == 40, "the arrow key scrolls down by 40 logical pixels");
    emp_check(press_and_measure(panel, LV_KEY_UP) == -40, "the arrow key scrolls up");
    emp_check(press_and_measure(panel, LV_KEY_UP) == 0, "the panel does not scroll above its start");
    const int32_t page = press_and_measure(panel, EMP_KEY_PAGE_DOWN);
    emp_check(page > 40 && page < lv_obj_get_height(panel), "a page is smaller than the height of the panel");
    emp_check(press_and_measure(panel, EMP_KEY_PAGE_UP) == -page, "the page key scrolls up");
    emp_check(press_and_measure(panel, LV_KEY_END) > page && lv_obj_get_scroll_bottom(panel) == 0,
              "End shows the end of the content");
    emp_check(press_and_measure(panel, LV_KEY_DOWN) == 0, "the panel does not scroll below its end");
    emp_check(press_and_measure(panel, LV_KEY_HOME) < 0 && lv_obj_get_scroll_y(panel) == 0, "Home shows the start");
    if (button_count > 0U) {
        press(LV_KEY_NEXT, 0);
        emp_check(lv_obj_has_state(find_component(panel, "Cancel"), LV_STATE_FOCUS_KEY), "Tab goes on to the button");
        press(LV_KEY_PREV, 0);
        emp_check(lv_obj_has_state(panel, LV_STATE_FOCUS_KEY), "Shift+Tab goes back to the panel");
    }
    close_dialog(dialog);
    emp_check(emp_test_resize(800, 600) == EMP_OK, "the window has its old size");
}

static void check_no_scroll_stop(void)
{
    lv_obj_t *dialog = open_tall_dialog(2);
    emp_check(emp_test_resize(800, 1200) == EMP_OK && emp_test_run(0) == EMP_OK, "the window is large");
    press(LV_KEY_NEXT, 0);
    emp_check(lv_obj_has_state(find_component(panel_of(dialog), "Cancel"), LV_STATE_FOCUS_KEY),
              "a panel that shows all of its content is not a stop of Tab");
    close_dialog(dialog);
    emp_check(emp_test_resize(800, 600) == EMP_OK, "the window has its old size");
}

/* --- Theme --- */

static bool has_text_color(const lv_obj_t *label, emp_color_t token)
{
    lv_color32_t color = {0};
    emp_check(emp_color_resolve(token, &color) == EMP_OK, "the theme has the color");
    const lv_color_t actual = lv_obj_get_style_text_color(label, LV_PART_MAIN);
    return actual.red == color.red && actual.green == color.green && actual.blue == color.blue;
}

/* Widgets in the top layer do not inherit from the screen. */
static void check_theme(void)
{
    static const emp_style_t reference_style = {.font = EMP_FONT_SANS, .text_size = EMP_TEXT_SM};
    lv_obj_t *reference = lv_label_create(emp_test_screen());
    emp_check(emp_style_apply(reference, &reference_style) == EMP_OK, "the label accepts the style");
    lv_obj_t *dialog = open_dialog(&(emp_dialog_desc_t){
        .title = "Title", .text = "Text", .buttons = two_buttons, .button_count = 2});
    lv_obj_t *own = lv_label_create(emp_dialog_content(dialog));
    lv_label_set_text(own, "Own");
    const emp_theme_t *const themes[] = {&emp_theme_light, &emp_theme_dark, &emp_theme_light};
    for (size_t i = 0; i < 3U; i++) {
        emp_check(emp_theme_set(themes[i]) == EMP_OK && emp_test_run(1000) == EMP_OK, "the app sets a theme");
        emp_check(has_text_color(own, (emp_color_t)EMP_POPOVER_FOREGROUND) &&
                      has_text_color(find_label(dialog, "Title"), (emp_color_t)EMP_POPOVER_FOREGROUND) &&
                      has_text_color(find_label(dialog, "Text"), (emp_color_t)EMP_MUTED_FOREGROUND),
                  "the texts of an open dialog have the colors of the theme");
        const lv_font_t *font = lv_obj_get_style_text_font(reference, LV_PART_MAIN);
        emp_check(lv_obj_get_style_text_font(own, LV_PART_MAIN) == font &&
                      lv_obj_get_style_text_font(find_label(dialog, "Text"), LV_PART_MAIN) == font,
                  "the texts of an open dialog have the font and the size of the theme");
    }
    close_dialog(dialog);
    lv_obj_delete(reference);
}

/* --- Errors --- */

static bool fails(lv_obj_t *parent, const emp_dialog_desc_t *desc, const char *word)
{
    last_error[0] = '\0';
    return emp_dialog_create(parent, desc) == NULL && emp_last_error() == EMP_ERROR_INVALID_ARGUMENT &&
           strstr(last_error, word) != NULL && open_dialogs() == 0U;
}

static void check_errors(void)
{
    static const emp_style_t wrong = {.name = "wrong", .pad = -1};
    static const emp_dialog_button_t wrong_buttons[] = {{.text = "OK", .variant = (emp_button_variant_t)9}};
    lv_obj_t *screen = emp_test_screen();
    emp_check(fails(NULL, NULL, "parent"), "a dialog needs a parent");
    emp_check(fails(screen, &(emp_dialog_desc_t){.title = "A", .variant = (emp_dialog_variant_t)2}, "variant"),
              "a wrong variant is an error");
    emp_check(fails(screen, &(emp_dialog_desc_t){.title = "A", .size = (emp_size_t)3}, "size"),
              "a wrong size is an error");
    emp_check(fails(screen, &(emp_dialog_desc_t){.title = "A", .button_count = 1}, "button"),
              "a number of buttons without the buttons is an error");
    emp_check(fails(screen, &(emp_dialog_desc_t){.title = "A", .buttons = wrong_buttons, .button_count = 1}, "variant"),
              "a wrong variant of a button is an error");
    emp_check(fails(screen, &(emp_dialog_desc_t){.title = "A", .style = &wrong}, "wrong"), "a wrong style is an error");
    const emp_dialog_desc_t many = {.title = "A", .buttons = two_buttons, .button_count = EMP_DIALOG_BUTTONS_MAX + 1};
    emp_check(emp_dialog_create(screen, &many) == NULL && emp_last_error() == EMP_ERROR_LIMIT_REACHED &&
                  strstr(last_error, "button_count") != NULL,
              "too many buttons are an error");
    emp_check(emp_dialog_close(screen) == EMP_ERROR_INVALID_ARGUMENT && emp_dialog_content(screen) == NULL &&
                  emp_dialog_close(NULL) == EMP_ERROR_INVALID_ARGUMENT,
              "a different widget is not a dialog");
}

int main(void)
{
    emp_check(emp_dialog_create(NULL, NULL) == NULL && emp_last_error() == EMP_ERROR_NOT_STARTED,
              "a dialog needs a running app");
    emp_log_set(record, NULL);
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_texts();
    check_content();
    check_sizes();
    check_scroll();
    check_keyboard_scroll(2);
    check_keyboard_scroll(0);
    check_no_scroll_stop();
    check_theme();
    check_errors();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_check(emp_dialog_close(NULL) == EMP_ERROR_NOT_STARTED, "the close function needs a running app");
    return emp_check_exit_code();
}
