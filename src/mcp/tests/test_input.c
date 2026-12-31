/* The tools that act as a user: click, press_key, type_text and scroll. The test app starts the server, because only the app can
 * allow the input. */

#include "../../platform/tests/socket_folder.h"
#include "agent.h"

#include <empennage/devtools.h>
#include <empennage/empennage.h>
#include <empennage/mcp.h>
#include <empennage/testkit.h>

#include <stdio.h>
#include <string.h>

static const emp_mcp_desc_t with_input = {.name = "Test", .allow_input = true};

/* --- The log --- */

static uint32_t input_messages; /* messages of the log that say that an agent can use the app */

static void read_log(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    const bool is_visible = level >= EMP_LOG_WARNING; /* The default log shows only these. */
    input_messages += is_visible && strstr(message, "can click and type") != NULL ? 1U : 0U;
}

/* --- Widgets --- */

static unsigned int clicks;

static void count_click(lv_obj_t *button, void *user_data)
{
    (void)button;
    (void)user_data;
    clicks++;
}

static lv_obj_t *add_column(lv_obj_t *parent)
{
    static const emp_style_t column = {.name = "column", .flow = EMP_COLUMN, .gap = 2, .w = EMP_FULL, .h = EMP_FIT};
    lv_obj_t *box = emp_box_create(parent, &(emp_box_desc_t){.style = &column});
    emp_check(box != NULL, "the column exists");
    return box;
}

static lv_obj_t *add_button(lv_obj_t *parent, const char *text)
{
    lv_obj_t *button = emp_button_create(parent, &(emp_button_desc_t){.text = text, .on_click = count_click});
    emp_check(button != NULL, "the button exists");
    return button;
}

static bool click(uint32_t widget)
{
    return agent_call("click", "{'widget':%u}", (unsigned int)widget);
}

/* --- Permission --- */

static void check_permission(void)
{
    lv_obj_t *button = add_button(emp_test_screen(), "Save");
    const uint32_t number = agent_find("'component':'button'");
    emp_check(!click(number) && agent_has_error("This app does not allow input from an agent") && agent_has_error("allow_input"),
              "without a server, no input is possible");
    emp_check(emp_mcp_start("Test") == EMP_OK && !click(number) && agent_has_error("does not allow input"),
              "emp_mcp_start allows no input");
    emp_check(emp_mcp_start_with(&with_input) == EMP_ERROR_ALREADY_STARTED && !click(number),
              "a second start does not allow input");
    emp_check(emp_mcp_stop() == EMP_OK && emp_mcp_start_with(&(emp_mcp_desc_t){.name = "Test"}) == EMP_OK && !click(number),
              "a descriptor allows no input if it does not say so");
    emp_check(clicks == 0U && input_messages == 0U, "the button got no click, and the log is silent");
    emp_check(emp_mcp_stop() == EMP_OK && emp_mcp_start_with(NULL) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_mcp_start_with(&(emp_mcp_desc_t){.allow_input = true}) == EMP_ERROR_INVALID_ARGUMENT,
              "a descriptor needs a name");
    emp_check(emp_mcp_start_with(&with_input) == EMP_OK && input_messages == 1U, "the log says that input is on");
    emp_check(click(number) && agent_widget() == number && clicks == 1U, "the button gets one click");
    emp_check(emp_mcp_stop() == EMP_OK && !click(number) && clicks == 1U, "input ends with the server");
    lv_obj_delete(button);
}

/* --- Click --- */

static void delete_button(lv_obj_t *button, void *user_data)
{
    (void)user_data;
    lv_obj_delete(button);
}

static void check_click(void)
{
    lv_obj_t *form = add_column(emp_test_screen());
    emp_check(emp_switch_create(form, &(emp_switch_desc_t){.text = "Mute"}) != NULL, "the switch exists");
    const uint32_t mute = agent_find("'component':'switch'");
    emp_check(click(mute) && agent_has("{'widget':") && agent_has("'value':true}"), "the answer has the new value");
    emp_check(click(mute) && agent_has("'value':false}"), "a second click turns the switch off");

    (void)add_button(form, "Text");
    clicks = 0;
    emp_check(click(agent_find("'text':'Text'")) && clicks == 1U, "a click on the text of a button is a click on the button");

    emp_check(emp_button_create(form, &(emp_button_desc_t){.text = "Remove", .on_click = delete_button}) != NULL,
              "the app has a button that deletes itself");
    emp_check(click(agent_find("'name':'Remove'")) && agent_has("'deleted':true}"), "the answer says that the widget is gone");
    lv_obj_delete(form);
}

/* What a hover callback of the app does to its widget */
typedef struct hover_action {
    lv_obj_t *widget;
    void (*change)(lv_obj_t *widget);
} hover_action_t;

static void change_in_hover(lv_event_t *event)
{
    const hover_action_t *action = lv_event_get_user_data(event);
    action->change(action->widget);
}

static void hide(lv_obj_t *widget)
{
    lv_obj_set_hidden(widget, true);
}

static void move_away(lv_obj_t *widget)
{
    lv_obj_set_pos(widget, 0, 100);
}

static void disable(lv_obj_t *widget)
{
    lv_obj_add_state(widget, LV_STATE_DISABLED);
}

static lv_obj_t *add_placed(lv_obj_t *parent, lv_obj_t *widget)
{
    emp_check(lv_obj_get_parent(widget) == parent, "the widget is on the page");
    lv_obj_set_ignore_layout(widget, true);
    lv_obj_set_pos(widget, 0, 0);
    return widget;
}

/* Two buttons are at the same place. The mouse changes the front one before the press. */
static void check_change_in_hover(void)
{
    static const struct {
        void (*change)(lv_obj_t *widget);
        const char *error;
        bool is_gone; /* The button behind it then gets clicks. */
    } cases[] = {{hide, "is hidden", true},
                 {move_away, "moved away", true},
                 {disable, "is disabled", false},
                 {lv_obj_clean, "deleted the widget", false}}; /* LVGL 9.6.1 cannot delete the widget below the mouse itself. */
    static const emp_style_t page = {.name = "page", .w = 100, .h = 100};
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        lv_obj_t *box = emp_box_create(emp_test_screen(), &(emp_box_desc_t){.style = &page});
        (void)add_placed(box, add_button(box, "Delete"));
        lv_obj_t *front = add_placed(box, add_button(box, "Preview"));
        hover_action_t action = {.widget = front, .change = cases[i].change};
        emp_check(lv_obj_add_event_cb(front, change_in_hover, LV_EVENT_HOVER_OVER, &action) != NULL, "the app waits for the mouse");
        const uint32_t number = agent_find("'text':'Preview'"); /* the text in the button */
        clicks = 0;
        emp_check(emp_test_mouse_move(-1, -1) == EMP_OK && !click(number) && agent_has_error(cases[i].error) && clicks == 0U,
                  "a widget that changes below the mouse gets no click, and the button behind it neither");
        emp_check(!cases[i].is_gone || (click(agent_find("'name':'Delete'")) && clicks == 1U),
                  "the agent can use the button behind it now");
        lv_obj_delete(box);
    }
}

/* The app can close the window while the mouse button or the key is down. The input was then successful. */
static void close_window(lv_event_t *event)
{
    if (lv_event_get_code(event) != LV_EVENT_KEY || lv_event_get_key(event) == LV_KEY_ESC) {
        emp_check(emp_window_close(lv_event_get_user_data(event)) == EMP_OK, "the callback closes the window");
    }
}

static void check_closed_window(void)
{
    static const lv_event_code_t codes[] = {LV_EVENT_PRESSED, LV_EVENT_KEY};
    for (size_t i = 0; i < sizeof(codes) / sizeof(codes[0]); i++) {
        emp_window_t *window = NULL;
        emp_check(emp_window_open(&(emp_window_desc_t){.width = 200, .height = 100}, &window) == EMP_OK, "a second window opens");
        lv_obj_t *button = add_button(emp_window_screen(window), "Close");
        emp_check(lv_obj_add_event_cb(button, close_window, codes[i], window) != NULL, "the button closes the window");
        const uint32_t number = agent_find("'name':'Close'");
        emp_check((codes[i] == LV_EVENT_KEY ? agent_call("press_key", "{'widget':%u,'key':'Escape'}", (unsigned int)number)
                                            : click(number)) &&
                      agent_has("'deleted':true}"),
                  "the answer says that the widget is gone");
    }
}

static void check_place(void)
{
    static const emp_style_t tall = {.name = "tall", .h = 400, .w = 10};
    static const emp_style_t list = {.name = "list", .flow = EMP_COLUMN, .w = 100, .h = 50};
    static const emp_style_t cover = {.name = "cover", .w = EMP_FULL, .h = EMP_FULL};
    lv_obj_t *box = emp_box_create(emp_test_screen(), &(emp_box_desc_t){.style = &list});
    lv_obj_set_scrollable(box, true);
    lv_obj_set_overflow_visible(box, false);
    emp_check(emp_box_create(box, &(emp_box_desc_t){.style = &tall}) != NULL, "the list has a long content");
    (void)add_button(box, "Last");
    clicks = 0;
    const uint32_t number = agent_find("'name':'Last'");
    emp_check(click(number) && clicks == 1U && lv_obj_get_scroll_top(box) > 0,
              "a widget below the end of a list scrolls into view");

    lv_obj_set_scrollable(box, false);
    lv_obj_scroll_to_y(box, 0, LV_ANIM_OFF);
    emp_check(!click(number) && agent_has_error("outside of the visible part"), "a widget that a user cannot see gets no click");
    lv_obj_set_scrollable(box, true);

    lv_obj_t *glass = emp_box_create(emp_test_screen(), &(emp_box_desc_t){.style = &cover});
    lv_obj_set_ignore_layout(glass, true);
    lv_obj_set_pos(glass, 0, 0);
    lv_obj_set_clickable(glass, true);
    emp_check(!click(number) && agent_has_error("covers") && clicks == 1U, "a widget below another widget gets no click");
    lv_obj_delete(glass);
    emp_check(click(number) && clicks == 2U, "the widget gets clicks again");
    lv_obj_delete(box);
}

/* The agent named the container and not the button, thus the action of the button would be a surprise. */
static void check_button_in_center(void)
{
    static const emp_style_t frame = {.name = "frame", .flow = EMP_COLUMN, .w = EMP_FIT, .h = EMP_FIT};
    lv_obj_t *box = emp_box_create(emp_test_screen(), &(emp_box_desc_t){.style = &frame});
    (void)add_button(box, "Delete");
    clicks = 0;
    emp_check(!click(agent_find("'styles':['box','frame']")) && agent_has_error("Click that widget") && clicks == 0U,
              "a click on a container does not press a button in its center");
    lv_obj_delete(box);
}

static void check_inspector(void)
{
    lv_obj_t *form = add_column(emp_test_screen());
    (void)add_button(form, "Save");
    const uint32_t number = agent_find("'name':'Save'");
    clicks = 0;
    emp_check(emp_inspector_start(0) == EMP_OK && emp_test_key(EMP_KEY_F12, 0) == EMP_OK && !click(number) &&
                  agent_has_error("The inspector is open") && clicks == 0U,
              "the agent does not change the selection of the developer");
    emp_check(emp_test_key(EMP_KEY_F12, 0) == EMP_OK && click(number) && clicks == 1U,
              "the agent continues without the inspector");
    emp_check(emp_inspector_stop() == EMP_OK, "the inspector stops");
    lv_obj_delete(form);
}

static void check_refusals(void)
{
    lv_obj_t *form = add_column(emp_test_screen());
    lv_obj_t *button = add_button(form, "Save");
    clicks = 0;
    const uint32_t number = agent_find("'name':'Save'");
    lv_obj_set_hidden(form, true);
    emp_check(!click(number) && agent_has_error("is hidden"), "a widget in a hidden container is hidden");
    lv_obj_set_hidden(form, false);
    lv_obj_add_state(button, LV_STATE_DISABLED);
    emp_check(!click(number) && agent_has_error("is disabled"), "a disabled widget gets no click");
    emp_check(!click(agent_find("'text':'Save'")) && agent_has_error("is disabled"), "the text of a disabled button is disabled");
    lv_obj_remove_state(button, LV_STATE_DISABLED);

    static const emp_dialog_button_t buttons[] = {{.text = "Close"}};
    emp_check(emp_dialog_create(form, &(emp_dialog_desc_t){.title = "First", .buttons = buttons, .button_count = 1}) != NULL,
              "a dialog opens");
    const uint32_t first = agent_find("'name':'Close'");
    lv_obj_t *second = emp_dialog_create(form, &(emp_dialog_desc_t){.title = "Second"});
    emp_check(!click(number) && agent_has_error("is behind a dialog") && !click(first) && agent_has_error("is behind a dialog"),
              "the window and the first dialog are behind the second dialog");
    lv_obj_delete(second);
    emp_check(click(first) && agent_has("'deleted':true") && click(number), "the button closes the first dialog");

    static const char *const sizes[] = {"Small", "Large"};
    emp_check(emp_select_create(form, &(emp_select_desc_t){.items = sizes, .item_count = 2, .accessible_name = "Size"}) != NULL,
              "the select exists");
    const uint32_t select = agent_find("'component':'select'");
    emp_check(click(select) && !click(number) && agent_has_error("behind an open list"), "an open list is not a dialog");
    emp_check(click(agent_find("'text':'Large'")) && agent_find("'name':'Size','value':1,'item':'Large',") == select,
              "the agent selects an item of the list");

    lv_obj_t *old_screen = emp_test_screen();
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_screen_load(screen);
    emp_check(!click(number) && agent_has_error("is hidden"), "a widget on a different screen is hidden");
    lv_screen_load(old_screen);
    lv_obj_delete(screen);

    emp_check(emp_test_mouse_move(1, 1) == EMP_OK && emp_test_mouse_button(true) == EMP_OK && !click(number) &&
                  agent_has_error("The user holds"),
              "the agent does not end the press of the user");
    emp_check(emp_test_mouse_button(false) == EMP_OK && click(number), "the agent continues after the release");
    lv_obj_delete(form);
}

/* --- Keyboard --- */

static bool press(uint32_t widget, const char *key)
{
    return agent_call("press_key", "{'widget':%u,'key':'%s'}", (unsigned int)widget, key);
}

static void check_keys(void)
{
    static const emp_tab_t pages[] = {{.text = "General"}, {.text = "Network"}};
    lv_obj_t *form = add_column(emp_test_screen());
    emp_check(emp_slider_create(form, &(emp_slider_desc_t){.max = 100, .step = 1, .accessible_name = "Volume"}) != NULL &&
                  emp_switch_create(form, &(emp_switch_desc_t){.text = "Mute"}) != NULL &&
                  emp_tabs_create(form, &(emp_tabs_desc_t){.tabs = pages, .tab_count = 2, .accessible_name = "Pages"}) != NULL,
              "the form has a slider, a switch and tabs");
    const uint32_t slider = agent_find("'component':'slider'");
    const uint32_t mute = agent_find("'component':'switch'");
    emp_check(press(slider, "Right") && agent_has("'value':1}") && press(slider, "End") && agent_has("'value':100}") &&
                  press(slider, "Home") && agent_has("'value':0}"),
              "the keys move the slider, and each answer has its value");
    emp_check(press(mute, "Space") && agent_has("'value':true}") && press(mute, "Space") && agent_has("'value':false}"),
              "Space turns the switch on and off");
    (void)add_button(form, "Save");
    clicks = 0;
    emp_check(press(agent_find("'name':'Save'"), "Enter") && clicks == 1U, "Enter clicks a button one time");
    emp_check(press(agent_find("'component':'tabs'"), "Right") && agent_has("'value':1,'item':'Network'}"),
              "the tab list has the focus for the tabs");
    emp_check(press(slider, "Tab") && press(mute, "F5"), "Tab and the function keys work");
    emp_check(!press(slider, "right") && agent_has_error("PageDown") && !press(slider, "F13") && !press(slider, "x") &&
                  agent_has_error("type_text"),
              "an unknown key is an error that names the keys");
    emp_check(agent_call("press_key", "{'widget':%u,'key':'Space','shift':true}", (unsigned int)mute) &&
                  agent_has("'value':true}"),
              "Shift and Space are a space, as in a window");
    static const char *const ignored[] = {"'Space','control':true", "'Space','alt':true", "'A','control':true,'alt':true", "'A'"};
    for (size_t i = 0; i < sizeof(ignored) / sizeof(ignored[0]); i++) {
        emp_check(!agent_call("press_key", "{'widget':%u,'key':%s}", (unsigned int)mute, ignored[i]) &&
                      agent_has_error("ignores the key"),
                  "a key that a window ignores is an error");
    }
    emp_check(agent_find("'name':'Mute','value':true") == mute, "an ignored key does not change the switch");
    lv_obj_delete(form);
}

static bool has_focus(const lv_obj_t *widget)
{
    return lv_group_get_focused(lv_obj_get_group(widget)) == widget;
}

static uint32_t selected;

static bool remember_selection(lv_obj_t *dialog, uint32_t index, void *user_data)
{
    (void)dialog;
    (void)user_data;
    selected = index;
    return true;
}

static void check_focus(void)
{
    lv_obj_t *form = add_column(emp_test_screen());
    emp_check(emp_label_create(form, &(emp_label_desc_t){.text = "Title"}) != NULL, "the form has a label");
    lv_obj_t *first = add_button(form, "First");
    lv_obj_t *second = add_button(form, "Second");
    const uint32_t title = agent_find("'component':'label','name':'Title'");
    const uint32_t first_number = agent_find("'name':'First'");
    emp_check(!press(title, "Enter") && agent_has_error("cannot have the focus"), "a label gets no keys");
    emp_check(press(title, "Escape"), "Escape needs no focus");
    emp_check(press(first_number, "Tab") && has_focus(second), "Tab goes from the widget to the next one");
    emp_check(agent_call("press_key", "{'widget':%u,'key':'Tab','shift':true}",
                         (unsigned int)agent_find("'name':'Second'")) && has_focus(first),
              "Shift and Tab go back");
    lv_obj_add_state(second, LV_STATE_DISABLED);
    emp_check(!press(agent_find("'name':'Second'"), "Enter") && agent_has_error("is disabled") && has_focus(first),
              "a disabled widget gets no key and no focus");

    emp_check(emp_dialog_create(form, &(emp_dialog_desc_t){.title = "Question", .dismissible = true}) != NULL, "a dialog opens");
    emp_check(!press(first_number, "Enter") && agent_has_error("is behind a dialog"), "a widget behind a dialog gets no key");
    emp_check(press(agent_find("'component':'dialog'"), "Escape") && agent_has("'deleted':true}"),
              "Escape closes the dialog");

    static const emp_dialog_button_t buttons[] = {{.text = "Keep"}, {.text = "Delete", .is_default = true}};
    selected = EMP_NO_INDEX;
    emp_check(emp_dialog_create(form, &(emp_dialog_desc_t){.title = "Delete?", .variant = EMP_DIALOG_DANGER, .buttons = buttons,
                                                           .button_count = 2, .on_select = remember_selection}) != NULL &&
                  press(agent_find("'component':'dialog'"), "Enter") && agent_has("'deleted':true}") && selected == 1U,
              "Enter selects the default button of a dialog, and not the first one");
    lv_obj_delete(form);
}

static bool type(uint32_t widget, const char *text)
{
    return agent_call("type_text", "{'widget':%u,'text':'%s'}", (unsigned int)widget, text);
}

static void check_text(void)
{
    lv_obj_t *form = add_column(emp_test_screen());
    emp_check(emp_text_input_create(form, &(emp_text_input_desc_t){.accessible_name = "Name"}) != NULL &&
                  emp_text_input_create(form, &(emp_text_input_desc_t){
                      .text = "42", .accessible_name = "Key", .read_only = true}) != NULL,
              "the form has two text inputs");
    const uint32_t name = agent_find("'name':'Name'");
    const uint32_t key = agent_find("'name':'Key'");
    emp_check(type(name, "Ada L") && agent_has("'value':'Ada L'}") && type(name, "\xC3\xB6we") &&
                  agent_has("'value':'Ada L\xC3\xB6we'}"),
              "the text goes to the cursor, and the answer has the content");
    emp_check(agent_call("press_key", "{'widget':%u,'key':'A','control':true}", (unsigned int)name) && type(name, "Bob") &&
                  agent_has("'value':'Bob'}"),
              "Ctrl and A select the content, and the text replaces it");
    emp_check(press(name, "Backspace") && agent_has("'value':'Bo'}"), "Backspace deletes a character");
    emp_check(!type(key, "1") && agent_has_error("is read-only"), "a read-only text input gets no text");

    emp_check(emp_clipboard_set_text("secret") == EMP_OK, "the user copied a text");
    static const char *const keys[] = {"C", "X", "V"};
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        emp_check(!agent_call("press_key", "{'widget':%u,'key':'%s','control':true}", (unsigned int)name, keys[i]) &&
                      agent_has_error("uses the clipboard"),
                  "no key uses the clipboard");
    }
    char text[16];
    emp_check(emp_clipboard_text(text, sizeof(text), NULL) == EMP_OK && strcmp(text, "secret") == 0, "the clipboard is the same");
    lv_obj_delete(form);
}

/* --- Scroll --- */

static void check_scroll(void)
{
    static const emp_style_t list = {.name = "list", .w = 100, .h = 50};
    static const emp_style_t content = {.name = "content", .w = 125, .h = 125};
    lv_obj_t *box = emp_box_create(emp_test_screen(), &(emp_box_desc_t){.style = &list});
    lv_obj_set_scrollable(box, true);
    lv_obj_set_overflow_visible(box, false);
    lv_obj_set_clickable(box, true);
    emp_check(emp_box_create(box, &(emp_box_desc_t){.style = &content}) != NULL, "the list has a content");
    const uint32_t number = agent_find("'styles':['box','list']");
    emp_check(agent_call("scroll", "{'widget':%u,'down':2}", (unsigned int)number) &&
                  agent_has("'scrolled_down':200,'scrolled_right':0}") && lv_obj_get_scroll_y(box) == 200,
              "two steps are 200 logical pixels");
    emp_check(agent_call("scroll", "{'widget':%u,'down':5,'right':-1}", (unsigned int)number) &&
                  agent_has("'scrolled_down':100,'scrolled_right':0}"),
              "the answer shows that the content is at its end");
    emp_check(agent_call("scroll", "{'widget':%u,'down':-1,'right':1}", (unsigned int)number) &&
                  agent_has("'scrolled_down':-100,'scrolled_right':100}"),
              "a negative number scrolls back");
    emp_check(agent_call("scroll", "{'widget':%u,'down':1e300}", (unsigned int)number) && agent_has("'scrolled_down':100,"),
              "a very large number is not an error");
    emp_check(!agent_call("scroll", "{'widget':%u}", (unsigned int)number) && agent_has_error("\"down\" or \"right\""),
              "a distance is necessary");

    /* The wheel would move the list behind the glass. */
    static const emp_style_t cover = {.name = "glass", .w = 100, .h = 50};
    lv_obj_scroll_to(box, 0, 0, LV_ANIM_OFF);
    lv_obj_t *glass = add_placed(box, emp_box_create(box, &(emp_box_desc_t){.style = &cover}));
    lv_obj_set_clickable(glass, true);
    hover_action_t action = {.widget = glass, .change = hide};
    emp_check(lv_obj_add_event_cb(glass, change_in_hover, LV_EVENT_HOVER_OVER, &action) != NULL, "the app waits for the mouse");
    emp_check(emp_test_mouse_move(-1, -1) == EMP_OK &&
                  !agent_call("scroll", "{'widget':%u,'down':1}", (unsigned int)agent_find("'styles':['box','glass']")) &&
                  agent_has_error("is hidden") && lv_obj_get_scroll_y(box) == 0,
              "a widget that hides below the mouse gets no wheel, and the list behind it neither");
    lv_obj_delete(box);
}

int main(void)
{
    (void)emp_test_empty_socket_folder();
    emp_log_set(read_log, NULL);
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    check_permission();
    emp_check(emp_mcp_start_with(&with_input) == EMP_OK, "the server starts again");
    check_click();
    check_change_in_hover();
    check_closed_window();
    check_place();
    check_button_in_center();
    check_inspector();
    check_refusals();
    check_keys();
    check_focus();
    check_text();
    check_scroll();
    agent_end();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_log_set(NULL, NULL);
    return emp_check_exit_code();
}
