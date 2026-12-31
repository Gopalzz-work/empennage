/* An open dialog takes all input of its window: keys, mouse and touch. Then the focus returns. */

#include "dialog_tools.h"

#include <stddef.h>
#include <string.h>

typedef struct app {
    unsigned int behind_clicks;
    unsigned int selections;
    uint32_t index;
    bool keep_open;
} app_t;

static const emp_dialog_button_t two_buttons[] = {
    {.text = "Cancel", .variant = EMP_BUTTON_OUTLINE},
    {.text = "Save", .variant = EMP_BUTTON_PRIMARY},
};

static void click_behind(lv_obj_t *button, void *user_data)
{
    app_t *app = user_data;
    (void)button;
    app->behind_clicks++;
}

static bool record_selection(lv_obj_t *dialog, uint32_t index, void *user_data)
{
    app_t *app = user_data;
    (void)dialog;
    app->selections++;
    app->index = index;
    return !app->keep_open;
}

static lv_obj_t *add_button(lv_obj_t *parent, const char *text, app_t *app)
{
    lv_obj_t *button =
        emp_button_create(parent, &(emp_button_desc_t){.text = text, .on_click = click_behind, .user_data = app});
    emp_check(button != NULL, "the app creates a button");
    return button;
}

static lv_obj_t *open_dialog(app_t *app, bool dismissible)
{
    lv_obj_t *dialog = emp_dialog_create(emp_test_screen(), &(emp_dialog_desc_t){
                                                                .title = "Save?",
                                                                .buttons = two_buttons,
                                                                .button_count = 2,
                                                                .dismissible = dismissible,
                                                                .on_select = record_selection,
                                                                .user_data = app,
                                                            });
    emp_check(dialog != NULL && emp_test_run(0) == EMP_OK, "the dialog opens");
    return dialog;
}

static bool has_ring(const lv_obj_t *widget)
{
    return lv_obj_has_state(widget, LV_STATE_FOCUS_KEY);
}

/* --- Keys --- */

/* Presses Tab several times. Each button of the dialog must get the ring, and a widget behind it must not. */
static void check_tab(uint32_t modifiers)
{
    app_t app = {0};
    lv_obj_t *behind = add_button(emp_test_screen(), "Behind", &app);
    lv_obj_t *dialog = open_dialog(&app, false);
    lv_obj_t *in_content = add_button(emp_dialog_content(dialog), "More", &app);
    lv_obj_t *const buttons[] = {
        find_component(panel_of(dialog), "Cancel"), find_component(panel_of(dialog), "Save"), in_content};
    unsigned int rings[3] = {0};
    for (int i = 0; i < 9; i++) {
        press(LV_KEY_NEXT, modifiers);
        unsigned int visible = 0;
        for (size_t j = 0; j < 3U; j++) {
            rings[j] += has_ring(buttons[j]) ? 1U : 0U;
            visible += has_ring(buttons[j]) ? 1U : 0U;
        }
        emp_check(visible == 1U && !has_ring(behind), "one button of the dialog has the ring");
    }
    emp_check(rings[0] == 3U && rings[1] == 3U && rings[2] == 3U, "Tab goes around in the dialog");
    lv_obj_delete(dialog);
    lv_obj_delete(behind);
}

static void check_keys(void)
{
    app_t app = {0};
    lv_obj_t *behind = add_button(emp_test_screen(), "Behind", &app);
    press(LV_KEY_NEXT, 0);
    lv_obj_t *dialog = open_dialog(&app, true);
    emp_check(!has_ring(behind), "the button behind the dialog has no ring");
    press(LV_KEY_ENTER, 0);
    emp_check(app.behind_clicks == 0U && app.selections == 0U, "Enter selects nothing before the user presses Tab");
    for (int i = 0; i < 3 && !has_ring(find_component(panel_of(dialog), "Save")); i++) {
        press(LV_KEY_NEXT, 0);
    }
    app.keep_open = true;
    press(LV_KEY_ENTER, 0);
    emp_check(app.selections == 1U && app.index == 1U && open_dialogs() == 1U,
              "Enter selects the button, and the app can keep the dialog open");
    emp_check(emp_test_text(" ") == EMP_OK && app.selections == 2U && app.index == 1U, "Space selects the button");
    press(LV_KEY_ESC, 0);
    emp_check(app.selections == 3U && app.index == EMP_NO_INDEX && open_dialogs() == 1U,
              "the app can also keep the dialog open after Escape");
    app.keep_open = false;
    press(LV_KEY_ESC, 0);
    emp_check(app.selections == 4U && open_dialogs() == 0U, "Escape closes the dialog");
    emp_check(app.behind_clicks == 0U && has_ring(behind), "the focus and its ring return to the button behind");
    press(LV_KEY_ENTER, 0);
    emp_check(app.behind_clicks == 1U, "the button behind the dialog gets the keys again");

    dialog = open_dialog(&app, false);
    press(LV_KEY_ESC, 0);
    emp_check(app.selections == 4U && open_dialogs() == 1U, "Escape has no effect if the dialog is not dismissible");
    lv_obj_delete(dialog);
    lv_obj_delete(behind);
}

/* No widget in the dialog can have the focus. */
static void check_escape_without_buttons(void)
{
    app_t app = {0};
    emp_check(emp_dialog_create(emp_test_screen(), &(emp_dialog_desc_t){
                                                       .title = "Info", .dismissible = true,
                                                       .on_select = record_selection, .user_data = &app}) != NULL,
              "the dialog opens");
    press(LV_KEY_NEXT, 0);
    press(LV_KEY_ESC, 0);
    emp_check(app.selections == 1U && open_dialogs() == 0U, "Escape closes a dialog without a button");
}

/* The text input uses most keys itself. */
static void check_text_input(void)
{
    app_t app = {0};
    lv_obj_t *behind = emp_text_input_create(emp_test_screen(), &(emp_text_input_desc_t){.placeholder = "Behind"});
    press(LV_KEY_NEXT, 0);
    lv_obj_t *dialog = open_dialog(&app, true);
    lv_obj_t *input = emp_text_input_create(emp_dialog_content(dialog), &(emp_text_input_desc_t){.placeholder = "Name"});
    emp_check(behind != NULL && input != NULL && emp_test_run(0) == EMP_OK, "the app creates two text inputs");
    emp_check(emp_test_text("a") == EMP_OK && emp_text_input_text(behind)[0] == '\0',
              "a text input behind the dialog gets no text");
    emp_check(emp_test_click(input) == EMP_OK && emp_test_text("b") == EMP_OK &&
                  strcmp(emp_text_input_text(input), "b") == 0,
              "a text input in the dialog gets the text");
    press(LV_KEY_NEXT, 0);
    emp_check(!lv_obj_has_state(input, LV_STATE_FOCUSED) && !lv_obj_has_state(behind, LV_STATE_FOCUSED),
              "Tab moves the focus from the text input to a button of the dialog");
    emp_check(emp_test_click(input) == EMP_OK, "the user clicks the text input again");
    press(LV_KEY_ESC, 0);
    emp_check(app.selections == 1U && open_dialogs() == 0U, "Escape closes the dialog while a text input has the focus");
    emp_check(emp_test_text("c") == EMP_OK && strcmp(emp_text_input_text(behind), "c") == 0 && has_ring(behind),
              "the focus returns to the text input behind the dialog");
    lv_obj_delete(behind);
}

/* --- Mouse and touch --- */

static void check_behind(void)
{
    app_t app = {0};
    lv_obj_t *behind = add_button(emp_test_screen(), "Behind", &app);
    static const emp_style_t list_style = {.w = 25, .h = 10, .top = 20};
    static const emp_style_t tall_style = {.w = 10, .h = 100};
    lv_obj_t *list = lv_obj_create(emp_test_screen());
    lv_obj_remove_style_all(list);
    lv_obj_t *tall = lv_obj_create(list);
    lv_obj_remove_style_all(tall);
    emp_check(emp_style_apply(list, &list_style) == EMP_OK && emp_style_apply(tall, &tall_style) == EMP_OK,
              "the list accepts the style");
    lv_obj_t *dialog = open_dialog(&app, false);
    click_at(10, 10);
    emp_check(!lv_obj_has_state(behind, LV_STATE_HOVERED), "a button behind the dialog has no hover state");
    emp_check(emp_test_touch(1, true, 10, 10) == EMP_OK && emp_test_touch(1, false, 10, 10) == EMP_OK,
              "a finger touches the UI behind the dialog");
    emp_check(app.behind_clicks == 0U && app.selections == 0U && open_dialogs() == 1U,
              "a click beside the dialog has no effect if the dialog is not dismissible");
    emp_check(emp_test_mouse_move(20, 100) == EMP_OK && emp_test_mouse_wheel(-1) == EMP_OK &&
                  lv_obj_get_scroll_y(list) == 0,
              "the wheel does not scroll a list behind the dialog");
    click_dialog_button(dialog, "Cancel");
    emp_check(app.selections == 1U && app.index == 0U && open_dialogs() == 0U, "a button closes the dialog");
    click_at(10, 10);
    emp_check(app.behind_clicks == 1U, "the UI gets the mouse again");
    lv_obj_clean(emp_test_screen());
}

static void check_click_beside(void)
{
    app_t app = {0};
    lv_obj_t *dialog = open_dialog(&app, true);
    lv_area_t panel;
    lv_obj_get_coords(panel_of(dialog), &panel);
    click_at((float)panel.x1 + 4, (float)panel.y1 + 4);
    click_at((float)lv_area_get_width(&panel) / 2 + (float)panel.x1, (float)panel.y1 + 30);
    emp_check(app.selections == 0U, "a click on the panel does not close the dialog");
    emp_check(emp_test_mouse_move(4, 4) == EMP_OK && emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_move((float)panel.x1 + 4, (float)panel.y1 + 4) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK && app.selections == 0U,
              "a press that ends on the panel does not close the dialog");
    emp_check(emp_test_mouse_button(true) == EMP_OK && emp_test_mouse_move(4, 4) == EMP_OK &&
                  emp_test_mouse_button(false) == EMP_OK && app.selections == 0U,
              "a press that starts on the panel does not close the dialog");
    click_at(4, 4);
    emp_check(app.selections == 1U && app.index == EMP_NO_INDEX && open_dialogs() == 0U,
              "a click beside the panel closes the dialog");
    (void)open_dialog(&app, true);
    emp_check(emp_test_touch(1, true, 4, 4) == EMP_OK && emp_test_touch(1, false, 4, 4) == EMP_OK &&
                  app.selections == 2U && open_dialogs() == 0U,
              "a touch beside the panel closes the dialog");
}

/* A timer or a message of a different thread can open a dialog while the user moves a slider. */
static void check_open_during_press(void)
{
    app_t app = {0};
    lv_obj_t *slider = lv_slider_create(emp_test_screen());
    lv_obj_set_pos(slider, 20, 20);
    lv_obj_set_size(slider, 200, 20);
    emp_check(emp_test_run(0) == EMP_OK && emp_test_mouse_move(60, 30) == EMP_OK &&
                  emp_test_mouse_button(true) == EMP_OK && emp_test_mouse_move(80, 30) == EMP_OK,
              "the user moves a slider");
    const int32_t value = lv_slider_get_value(slider);
    lv_obj_t *dialog = open_dialog(&app, true);
    emp_check(value > 0 && emp_test_mouse_move(180, 30) == EMP_OK && lv_slider_get_value(slider) == value,
              "the slider does not move behind the dialog");
    emp_check(emp_test_mouse_button(false) == EMP_OK && app.selections == 0U && open_dialogs() == 1U &&
                  !lv_obj_has_state(slider, LV_STATE_PRESSED),
              "the release ends the press and does not close the dialog");
    lv_obj_delete(dialog);
    click_at(180, 30);
    emp_check(lv_slider_get_value(slider) > value, "the slider works again after the dialog");
    lv_obj_delete(slider);
}

/* --- The previous widget --- */

typedef enum change {
    DELETE_WIDGET,
    HIDE_WIDGET,
    DISABLE_WIDGET,
    CHANGE_COUNT
} change_t;

static void check_previous(change_t change)
{
    app_t app = {0};
    app_t other_app = {0};
    lv_obj_t *previous = add_button(emp_test_screen(), "Previous", &app);
    lv_obj_t *other = add_button(emp_test_screen(), "Other", &other_app);
    emp_check(emp_test_run(0) == EMP_OK, "the buttons have their places");
    lv_group_focus_obj(previous);
    (void)open_dialog(&app, true);
    if (change == DELETE_WIDGET) {
        lv_obj_delete(previous);
    } else if (change == HIDE_WIDGET) {
        lv_obj_set_hidden(previous, true);
    } else {
        lv_obj_set_state(previous, LV_STATE_DISABLED, true);
    }
    press(LV_KEY_ESC, 0);
    emp_check(open_dialogs() == 0U, "the dialog closes");
    press(LV_KEY_ENTER, 0);
    emp_check(app.behind_clicks == 0U, "a widget that is deleted, hidden or disabled gets no key");
    press(LV_KEY_NEXT, 0);
    emp_check(has_ring(other), "Tab goes to the other widget");
    other_app.behind_clicks = 0;
    press(LV_KEY_ENTER, 0);
    emp_check(other_app.behind_clicks == 1U, "the other widget gets the keys");
    lv_obj_clean(emp_test_screen());
}

/* --- Memory --- */

static void check_steady_frame(void)
{
    app_t app = {.keep_open = true};
    lv_obj_t *dialog = open_dialog(&app, true);
    click_dialog_button(dialog, "Save");
    press(LV_KEY_NEXT, 0);
    press(LV_KEY_NEXT, 0);
    emp_check(emp_test_run(1000) == EMP_OK, "the first frames load the glyphs");
    const uint64_t before = emp_test_own_allocation_count();
    for (int i = 0; i < 4; i++) {
        press(LV_KEY_NEXT, 0);
        press(LV_KEY_ESC, 0);
        emp_check(emp_test_run(200) == EMP_OK, "the dialog draws its states");
    }
    emp_check(emp_test_own_allocation_count() == before, "an open dialog allocates no memory");
    const uint64_t idle = emp_test_allocation_count();
    const uint32_t frames = emp_test_frame_count();
    emp_check(emp_test_run(500) == EMP_OK && emp_test_allocation_count() == idle && emp_test_frame_count() == frames,
              "an idle dialog draws nothing and allocates nothing");
    lv_obj_delete(dialog);
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_tab(0);
    check_tab(EMP_MODIFIER_SHIFT);
    check_keys();
    check_escape_without_buttons();
    check_text_input();
    check_behind();
    check_click_beside();
    check_open_during_press();
    for (int change = 0; change < CHANGE_COUNT; change++) {
        check_previous((change_t)change);
    }
    check_steady_frame();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
