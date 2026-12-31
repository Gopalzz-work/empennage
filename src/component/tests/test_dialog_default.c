/* The default button of a dialog: Enter selects it, except if a different widget uses Enter. */

#include "dialog_tools.h"

#include <emp_internal/input.h>

#include <stddef.h>

typedef struct app {
    unsigned int selections;
    uint32_t index;
    unsigned int submits;
    unsigned int clicks;
    bool keep_open;
    lv_obj_t *next; /* on_submit gives the focus to this widget. NULL: the focus stays. */
} app_t;

static const emp_dialog_button_t buttons[] = {
    {.text = "Cancel", .variant = EMP_BUTTON_OUTLINE},
    {.text = "Save", .is_default = true},
    {.text = "Help", .variant = EMP_BUTTON_OUTLINE},
};

static bool record_selection(lv_obj_t *dialog, uint32_t index, void *user_data)
{
    app_t *app = user_data;
    (void)dialog;
    app->selections++;
    app->index = index;
    return !app->keep_open;
}

static lv_obj_t *open_dialog(app_t *app, emp_dialog_variant_t variant)
{
    lv_obj_t *dialog = emp_dialog_create(emp_test_screen(), &(emp_dialog_desc_t){
                                                                .title = "Save?",
                                                                .buttons = buttons,
                                                                .button_count = 3,
                                                                .variant = variant,
                                                                .dismissible = true,
                                                                .on_select = record_selection,
                                                                .user_data = app,
                                                            });
    emp_check(dialog != NULL && emp_test_run(0) == EMP_OK, "the dialog opens");
    return dialog;
}

static bool has_focus(lv_obj_t *dialog, const char *name)
{
    return lv_obj_has_state(find_component(panel_of(dialog), name), LV_STATE_FOCUSED);
}

static bool selected(const app_t *app, unsigned int selections, uint32_t index)
{
    return app->selections == selections && app->index == index;
}

/* --- The focus --- */

static void check_keys(void)
{
    app_t app = {.keep_open = true};
    lv_obj_t *dialog = open_dialog(&app, EMP_DIALOG_DEFAULT);
    emp_check(has_focus(dialog, "Save"), "the default button has the focus when the dialog opens");
    press(LV_KEY_ENTER, 0);
    emp_check(selected(&app, 1, 1), "Enter selects the default button one time");
    emp_check(emp_test_text(" ") == EMP_OK && selected(&app, 2, 1), "Space selects the default button");
    press(LV_KEY_NEXT, 0);
    emp_check(has_focus(dialog, "Help"), "Tab continues from the default button");
    press(LV_KEY_ENTER, 0);
    emp_check(selected(&app, 3, 2), "Enter selects only the button with the focus");
    press(LV_KEY_PREV, 0);
    press(LV_KEY_NEXT, EMP_MODIFIER_SHIFT);
    emp_check(has_focus(dialog, "Cancel"), "Shift+Tab goes back to the first button");
    press(LV_KEY_ENTER, 0);
    emp_check(selected(&app, 4, 0), "Enter selects the first button");
    app.keep_open = false;
    press(LV_KEY_ESC, 0);
    emp_check(selected(&app, 5, EMP_NO_INDEX) && open_dialogs() == 0U, "Escape does not select the default button");
}

static void check_danger(void)
{
    app_t app = {.keep_open = true};
    lv_obj_t *dialog = open_dialog(&app, EMP_DIALOG_DANGER);
    emp_check(!has_focus(dialog, "Cancel") && !has_focus(dialog, "Save") && !has_focus(dialog, "Help"),
              "no button has the focus when a danger dialog opens");
    emp_check(emp_test_text(" ") == EMP_OK && app.selections == 0U, "Space selects nothing");
    press(LV_KEY_ENTER, 0);
    emp_check(selected(&app, 1, 1), "Enter selects the default button without a widget with the focus");
    press(LV_KEY_NEXT, 0);
    emp_check(has_focus(dialog, "Cancel"), "the first Tab goes to the first button");
    app.keep_open = false;
    press(LV_KEY_ESC, 0);
    emp_check(selected(&app, 2, EMP_NO_INDEX) && open_dialogs() == 0U, "Escape closes the danger dialog");
}

/* --- Other widgets with the focus --- */

static void submit(lv_obj_t *input, const char *text, void *user_data)
{
    app_t *app = user_data;
    (void)input;
    (void)text;
    app->submits++;
    if (app->next != NULL) {
        lv_group_focus_obj(app->next);
    }
}

static void check_text_input(void)
{
    app_t app = {.keep_open = true};
    lv_obj_t *content = emp_dialog_content(open_dialog(&app, EMP_DIALOG_DEFAULT));
    lv_obj_t *plain = emp_text_input_create(content, &(emp_text_input_desc_t){.placeholder = "Name"});
    lv_obj_t *submits = emp_text_input_create(
        content, &(emp_text_input_desc_t){.placeholder = "Search", .on_submit = submit, .user_data = &app});
    emp_check(plain != NULL && submits != NULL, "the app creates two text inputs");
    lv_group_focus_obj(plain);
    press(LV_KEY_ENTER, 0);
    emp_check(selected(&app, 1, 1), "Enter in a text input selects the default button one time");
    lv_group_focus_obj(submits);
    press(LV_KEY_ENTER, 0);
    emp_check(app.submits == 1U && app.selections == 1U, "with on_submit, only on_submit runs");
    app.next = plain;
    press(LV_KEY_ENTER, 0);
    emp_check(app.submits == 2U && app.selections == 1U, "on_submit can move the focus, and still only on_submit runs");
    lv_obj_delete(plain);
    press(LV_KEY_ENTER, 0);
    emp_check(selected(&app, 2, 1), "Enter selects the default button after the widget with the focus is deleted");
    app.keep_open = false;
    press(LV_KEY_ENTER, 0);
    emp_check(selected(&app, 3, 1) && open_dialogs() == 0U, "the default button closes the dialog");
}

static void count_click(lv_event_t *event)
{
    app_t *app = lv_event_get_user_data(event);
    app->clicks++;
}

static void click_button(lv_obj_t *button, void *user_data)
{
    app_t *app = user_data;
    (void)button;
    app->clicks++;
}

static void check_other_widgets(void)
{
    app_t app = {.keep_open = true};
    lv_obj_t *dialog = open_dialog(&app, EMP_DIALOG_DEFAULT);
    lv_obj_t *content = emp_dialog_content(dialog);
    lv_obj_t *checkbox = emp_checkbox_create(content, &(emp_checkbox_desc_t){.text = "All"});
    lv_group_focus_obj(checkbox);
    press(LV_KEY_ENTER, 0);
    emp_check(selected(&app, 1, 1), "Enter on a checkbox selects the default button");

    lv_obj_t *button = emp_button_create(
        content, &(emp_button_desc_t){.text = "More", .on_click = click_button, .user_data = &app});
    lv_group_focus_obj(button);
    press(LV_KEY_ENTER, 0);
    emp_check(app.clicks == 1U && app.selections == 1U, "a button in the content keeps Enter");

    lv_obj_t *plain = lv_button_create(content);
    emp_check(emp_focus_join(plain) == EMP_OK && lv_obj_add_event_cb(plain, count_click, LV_EVENT_CLICKED, &app) != NULL,
              "a button of LVGL joins the dialog");
    lv_group_focus_obj(plain);
    press(LV_KEY_ENTER, 0);
    emp_check(app.clicks == 2U && app.selections == 1U, "a button of LVGL keeps Enter");

    static const char *const items[] = {"One", "Two"};
    lv_obj_t *select =
        emp_select_create(content, &(emp_select_desc_t){.items = items, .item_count = 2, .accessible_name = "Number"});
    lv_group_focus_obj(select);
    press(LV_KEY_ENTER, 0);
    press(LV_KEY_DOWN, 0);
    press(LV_KEY_ENTER, 0);
    emp_check(app.selections == 1U, "a select and its open list keep Enter");
    lv_obj_delete(dialog);
}

/* --- The state of the default button --- */

static void check_changed_button(void)
{
    app_t app = {.keep_open = true};
    lv_obj_t *dialog = open_dialog(&app, EMP_DIALOG_DANGER);
    lv_obj_t *save = find_component(panel_of(dialog), "Save");
    lv_obj_set_state(save, LV_STATE_DISABLED, true);
    press(LV_KEY_ENTER, 0);
    emp_check(app.selections == 0U, "Enter does not select a disabled default button");
    lv_obj_set_state(save, LV_STATE_DISABLED, false);
    lv_obj_set_hidden(save, true);
    press(LV_KEY_ENTER, 0);
    emp_check(app.selections == 0U, "Enter does not select a hidden default button");
    lv_obj_delete(save);
    press(LV_KEY_ENTER, 0);
    emp_check(app.selections == 0U, "Enter does not select a deleted default button");
    lv_obj_delete(dialog);
}

/* --- More than one dialog --- */

static void open_from_input(lv_obj_t *input, const char *text, void *user_data)
{
    (void)input;
    (void)text;
    (void)open_dialog(user_data, EMP_DIALOG_DEFAULT);
}

/* One press of Enter has one effect, also if it opens a dialog and the user holds the key. */
static void check_open_with_enter(void)
{
    app_t app = {0};
    emp_window_t *window = NULL;
    emp_check(emp_window_open(NULL, &window) == EMP_OK && emp_test_select_window(window) == EMP_OK,
              "a second window opens");
    lv_obj_t *input = emp_text_input_create(
        emp_test_screen(),
        &(emp_text_input_desc_t){.placeholder = "Command", .on_submit = open_from_input, .user_data = &app});
    lv_group_focus_obj(input);
    emp_input_t key = {.kind = EMP_INPUT_KEY, .key = LV_KEY_ENTER, .pressed = true};
    emp_check(emp_window_input(window, &key) == EMP_OK && open_dialogs() == 1U, "Enter opens a dialog");
    key.repeated = true;
    emp_check(emp_window_input(window, &key) == EMP_OK && emp_window_input(window, &key) == EMP_OK,
              "the user holds Enter");
    key = (emp_input_t){.kind = EMP_INPUT_KEY, .key = LV_KEY_ENTER};
    emp_check(emp_window_input(window, &key) == EMP_OK && app.selections == 0U && open_dialogs() == 1U,
              "the same press does not select the default button");
    press(LV_KEY_ENTER, 0);
    emp_check(selected(&app, 1, 1) && open_dialogs() == 0U, "the next press selects it");
    emp_check(emp_window_close(window) == EMP_OK && emp_test_select_window(NULL) == EMP_OK, "the second window closes");
}

static bool open_next(lv_obj_t *dialog, uint32_t index, void *user_data)
{
    (void)dialog;
    (void)index;
    (void)open_dialog(user_data, EMP_DIALOG_DEFAULT);
    return true;
}

static void check_next_dialog(void)
{
    app_t app = {0};
    const emp_dialog_desc_t desc = {.title = "First", .buttons = buttons, .button_count = 3,
                                    .variant = EMP_DIALOG_DANGER, .on_select = open_next, .user_data = &app};
    emp_check(emp_dialog_create(emp_test_screen(), &desc) != NULL, "the first dialog opens");
    press(LV_KEY_ENTER, 0);
    emp_check(open_dialogs() == 1U && app.selections == 0U, "one press of Enter selects only in the first dialog");
    press(LV_KEY_ENTER, 0);
    emp_check(open_dialogs() == 0U && selected(&app, 1, 1), "the next press selects in the second dialog");
}

static void check_stack(void)
{
    app_t app = {.keep_open = true};
    lv_obj_t *dialog = open_dialog(&app, EMP_DIALOG_DANGER);
    lv_obj_t *upper = emp_dialog_create(emp_test_screen(), &(emp_dialog_desc_t){.title = "Upper"});
    press(LV_KEY_ENTER, 0);
    emp_check(upper != NULL && app.selections == 0U, "Enter does not reach the dialog below");
    lv_obj_delete(upper);
    press(LV_KEY_ENTER, 0);
    emp_check(selected(&app, 1, 1), "the dialog below gets Enter again");
    lv_obj_delete(dialog);
    press(LV_KEY_ENTER, 0);
    emp_check(app.selections == 1U, "a closed dialog gets no key");
}

static void check_error(void)
{
    static const emp_dialog_button_t two_defaults[] = {
        {.text = "Yes", .is_default = true},
        {.text = "No", .is_default = true},
    };
    const emp_dialog_desc_t desc = {.title = "A", .buttons = two_defaults, .button_count = 2};
    emp_check(emp_dialog_create(emp_test_screen(), &desc) == NULL && emp_last_error() == EMP_ERROR_INVALID_ARGUMENT &&
                  open_dialogs() == 0U,
              "two default buttons are an error");
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_keys();
    check_danger();
    check_text_input();
    check_other_widgets();
    check_changed_button();
    check_open_with_enter();
    check_next_dialog();
    check_stack();
    check_error();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
