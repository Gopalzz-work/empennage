/* The mouse, a finger, the keys and the letters open the list, move in it, select an item and close it. */

#include "dialog_tools.h"
#include "select_app.h"

static select_app_t app;
static lv_obj_t *city; /* the select of all tests. Hamburg is selected at the start of each test. */

static bool is_open(void)
{
    return select_app_list() != NULL;
}

static void start(void)
{
    if (is_open()) {
        select_app_key(LV_KEY_ESC);
    }
    emp_check(emp_select_set_selected(city, 0) == EMP_OK && emp_test_run(2000) == EMP_OK && !is_open(), "a test starts");
    app = (select_app_t){0};
}

/* Opens the list with the keyboard. */
static void start_open(void)
{
    start();
    lv_group_focus_obj(city);
    select_app_key(LV_KEY_ENTER);
    emp_check(is_open() && select_app_active("Hamburg"), "Enter opens the list at the selected item");
}

static bool has_choice(uint32_t index)
{
    return !is_open() && app.changes == 1U && app.index == index && !app.was_open && emp_select_selected(city) == index;
}

/* --- Mouse and touch --- */

static void check_mouse(void)
{
    start();
    emp_check(emp_test_click(city) == EMP_OK && is_open() && app.changes == 0U, "a click opens the list");
    emp_check(select_app_marked("Hamburg"), "the selected item has the check mark");
    select_app_click("Bonn");
    emp_check(has_choice(4), "a click selects an item and closes the list");
    emp_check(lv_obj_has_state(city, LV_STATE_FOCUSED), "the focus returns to the select");

    emp_check(emp_test_run(0) == EMP_OK && emp_test_click(city) == EMP_OK, "the list opens again");
    select_app_click("Bonn");
    emp_check(!is_open() && app.changes == 1U, "a click on the selected item does not call the app");

    emp_check(emp_test_run(0) == EMP_OK && emp_test_click(city) == EMP_OK && is_open(), "the list opens again");
    click_at(390, 490);
    emp_check(!is_open() && app.changes == 1U && emp_select_selected(city) == 4U, "a click beside the list closes it");
    emp_check(emp_test_run(0) == EMP_OK && emp_test_click(city) == EMP_OK && emp_test_run(0) == EMP_OK &&
                  emp_test_click(city) == EMP_OK && !is_open(),
              "a click on the select closes its open list");
}

static void check_cancel(void)
{
    start();
    lv_area_t first;
    lv_area_t second;
    emp_check(emp_test_click(city) == EMP_OK && emp_test_run(0) == EMP_OK, "the list opens");
    lv_obj_get_coords(select_app_row("Berlin"), &first);
    lv_obj_get_coords(select_app_row("Bremen"), &second);
    emp_check(emp_test_mouse_move((float)first.x1 + 20, (float)first.y1 + 9) == EMP_OK &&
                  emp_test_mouse_button(true) == EMP_OK &&
                  emp_test_mouse_move((float)first.x1 + 22, (float)first.y1 + 9) == EMP_OK &&
                  emp_test_mouse_move(395, (float)second.y1 + 9) == EMP_OK && emp_test_mouse_button(false) == EMP_OK,
              "the mouse leaves the list before the release");
    emp_check(is_open() && app.changes == 0U, "this is not a click");
}

static void check_wheel(void)
{
    start();
    emp_check(emp_test_click(city) == EMP_OK && emp_test_run(0) == EMP_OK, "the list opens");
    lv_area_t row;
    lv_obj_get_coords(select_app_row("Hannover"), &row);
    emp_check(emp_test_mouse_move((float)row.x1 + 20, (float)row.y1 + 9) == EMP_OK && emp_test_mouse_wheel(-3) == EMP_OK,
              "the user turns the wheel");
    emp_check(select_app_row("Zurich") != NULL && is_open(), "the list scrolls to its end");
    select_app_click("Zurich");
    emp_check(has_choice(13), "the user selects an item that was not visible");
}

static void tap(const lv_obj_t *widget)
{
    lv_area_t place;
    lv_obj_get_coords(widget, &place);
    const float x = (float)place.x1 + 30;
    const float y = (float)place.y1 + 12;
    emp_check(emp_test_touch(1, true, x, y) == EMP_OK && emp_test_touch(1, false, x, y) == EMP_OK, "a finger taps");
}

static void check_touch(void)
{
    start();
    tap(city);
    emp_check(is_open() && emp_test_run(0) == EMP_OK, "a tap opens the list");
    lv_area_t row;
    lv_obj_get_coords(select_app_row("Newark"), &row);
    const float x = (float)row.x1 + 30;
    float y = (float)row.y1 + 12;
    emp_check(emp_test_touch(1, true, x, y) == EMP_OK, "a finger touches an item");
    for (int i = 0; i < 12; i++) {
        y -= 10;
        emp_check(emp_test_touch(1, true, x, y) == EMP_OK && emp_test_run(20) == EMP_OK, "the finger moves up");
    }
    emp_check(emp_test_touch(1, false, x, y) == EMP_OK && emp_test_run(1000) == EMP_OK, "the finger leaves the screen");
    emp_check(is_open() && app.changes == 0U && select_app_row("Dresden") != NULL, "a drag scrolls and selects nothing");
    tap(select_app_row("Munich"));
    emp_check(has_choice(11), "a tap selects an item");
}

/* --- Keys --- */

static void check_open_keys(void)
{
    static const uint32_t keys[] = {LV_KEY_ENTER, LV_KEY_UP, LV_KEY_DOWN};
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        start();
        lv_group_focus_obj(city);
        select_app_key(keys[i]);
        emp_check(is_open() && select_app_active("Hamburg"), "the key opens the list and does not move");
    }
    start();
    lv_group_focus_obj(city);
    emp_check(emp_test_hold_text(" ", 5) == EMP_OK && is_open() && app.changes == 0U,
              "Space opens the list, and a held key does nothing more");
    start();
    lv_group_focus_obj(city);
    select_app_type("b");
    emp_check(!is_open() && app.changes == 0U, "a letter does not change the closed select");
}

static void check_moves(void)
{
    static const struct {
        uint32_t key;
        const char *text;
    } steps[] = {
        {LV_KEY_UP, "Hamburg"},         {LV_KEY_DOWN, "Berlin"},      {LV_KEY_DOWN, "Hannover"},
        {LV_KEY_UP, "Berlin"},          {LV_KEY_END, "Zurich"},       {LV_KEY_DOWN, "Zurich"},
        {EMP_KEY_PAGE_UP, "Bremen"},    {EMP_KEY_PAGE_UP, "Hamburg"}, {EMP_KEY_PAGE_DOWN, "Nice"},
        {EMP_KEY_PAGE_DOWN, "Zurich"},  {LV_KEY_HOME, "Hamburg"},     {LV_KEY_RIGHT, "Hamburg"},
        {LV_KEY_BACKSPACE, "Hamburg"},  {EMP_KEY_COPY, "Hamburg"},    {EMP_KEY_F1, "Hamburg"},
    };
    start_open();
    for (size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
        select_app_key(steps[i].key);
        emp_check(select_app_active(steps[i].text), steps[i].text);
        emp_check(select_app_marked(select_app_row("Hamburg") != NULL ? "Hamburg" : NULL), "the check mark does not move");
    }
    emp_check(app.changes == 0U && emp_select_selected(city) == 0U, "a move selects nothing");
}

static void check_select_keys(void)
{
    start_open();
    select_app_key(LV_KEY_DOWN);
    select_app_key(LV_KEY_ENTER);
    emp_check(has_choice(1), "Enter selects the item");
    emp_check(lv_obj_has_state(city, LV_STATE_FOCUS_KEY), "the select shows its ring again");
    select_app_key(LV_KEY_ENTER);
    emp_check(is_open() && select_app_active("Berlin") && select_app_marked("Berlin"), "the list opens at the new item");
    select_app_key(LV_KEY_ENTER);
    emp_check(!is_open() && app.changes == 1U, "Enter on the selected item does not call the app");
    start_open();
    select_app_key(LV_KEY_END);
    select_app_type(" ");
    emp_check(has_choice(13), "Space selects the item");
}

static void check_close_keys(void)
{
    lv_obj_t *next = emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Next"});
    static const struct {
        uint32_t key;
        uint32_t modifiers;
    } keys[] = {{LV_KEY_ESC, 0}, {LV_KEY_NEXT, 0}, {LV_KEY_NEXT, EMP_MODIFIER_SHIFT}};
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        start_open();
        select_app_key(LV_KEY_DOWN);
        press(keys[i].key, keys[i].modifiers);
        emp_check(!is_open() && app.changes == 0U && emp_select_selected(city) == 0U, "the key closes without a change");
        emp_check(lv_obj_has_state(city, LV_STATE_FOCUS_KEY) && !lv_obj_has_state(next, LV_STATE_FOCUSED),
                  "the focus returns to the select");
    }
    press(LV_KEY_NEXT, 0);
    emp_check(lv_obj_has_state(next, LV_STATE_FOCUS_KEY), "the next Tab goes to the next component");
    lv_obj_delete(next);
}

/* --- Letters --- */

static void check_typed(const char *text, const char *expected)
{
    start_open();
    select_app_type(text);
    emp_check(select_app_active(expected), text);
}

static void check_letters(void)
{
    check_typed("b", "Berlin");
    check_typed("B", "Berlin");
    check_typed("bo", "Bonn");
    check_typed("BR", "Bremen");
    check_typed("newa", "Newark");
    check_typed("ni", "Nice");
    check_typed("bbb", "Bonn");
    check_typed("bbbb", "Berlin");
    check_typed("x", "Hamburg");
    check_typed("h", "Hannover");
    check_typed("ha", "Hannover");
    check_typed("e", "Essen");
    check_typed("\xC3\xA9", "\xC3\x89vian"); /* a small e with an accent finds the capital letter */
    check_typed("\xC3\x89V", "\xC3\x89vian");
}

static void check_letter_time(void)
{
    start_open();
    select_app_type("n");
    emp_check(emp_test_run(900) == EMP_OK, "the user waits a short time");
    select_app_type("i");
    emp_check(select_app_active("Nice"), "both letters are one search");
    emp_check(emp_test_run(1100) == EMP_OK, "the user waits a long time");
    select_app_type("e");
    emp_check(select_app_active("\xC3\x89vian") == false && select_app_active("Essen"), "the letter starts a new search");
    emp_check(emp_test_run(1100) == EMP_OK, "the user waits a long time");
    select_app_type("n");
    emp_check(emp_test_run(1100) == EMP_OK && select_app_active("New York"), "the first item with this letter");
    select_app_type("n");
    emp_check(select_app_active("Newark"), "the same letter goes to the next item");
    select_app_key(LV_KEY_ENTER);
    emp_check(has_choice(9), "Enter selects the item that the letters found");
}

/* Pairs of a capital letter and a small letter from each range of Latin letters */
static void check_latin(void)
{
    static const char *const items[] = {
        "0",        "\xC3\x9E",     "\xC3\x97", "\xC4\xB0", "\xC4\x8C",     "\xC5\x81",
        "\xC5\x90", "\xC5\xB8",     "\xC5\xBD", "\xC8\x98", "\xE1\xBA\x9E", "\xE1\xBB\x86",
    };
    static const char *const typed[] = {
        "0",        "\xC3\xBE",     "\xC3\x97", "i",        "\xC4\x8D",     "\xC5\x82",
        "\xC5\x91", "\xC3\xBF",     "\xC5\xBE", "\xC8\x99", "\xC3\x9F",     "\xE1\xBB\x87",
    };
    start();
    lv_obj_t *select = emp_select_create(emp_test_screen(), &(emp_select_desc_t){.items = items,
                                                                                 .item_count = 12,
                                                                                 .accessible_name = "Letters"});
    lv_group_focus_obj(select);
    select_app_key(LV_KEY_ENTER);
    for (size_t i = 0; i < sizeof(typed) / sizeof(typed[0]); i++) {
        select_app_type(typed[i]);
        emp_check(select_app_active(items[i]), "a small letter finds its capital letter");
        emp_check(emp_test_run(1100) == EMP_OK, "the user waits");
    }
    select_app_type("\xC3\xB7"); /* The division sign is not the small form of the multiplication sign. */
    emp_check(select_app_active("\xE1\xBB\x86"), "a sign is not a letter");
    lv_obj_delete(select);
}

/* --- Disabled and in a dialog --- */

static void check_disabled(void)
{
    start();
    lv_obj_set_state(city, LV_STATE_DISABLED, true);
    emp_check(emp_test_click(city) == EMP_OK && !is_open(), "a disabled select does not open");
    lv_obj_set_state(city, LV_STATE_DISABLED, false);
    start_open();
    lv_obj_set_state(city, LV_STATE_DISABLED, true);
    emp_check(!is_open() && app.changes == 0U && emp_test_run(20) == EMP_OK, "the list closes if the app disables the select");
    lv_obj_set_state(city, LV_STATE_DISABLED, false);
}

static void check_set_selected(void)
{
    start_open();
    select_app_key(LV_KEY_DOWN);
    emp_check(emp_select_set_selected(city, 3) == EMP_OK && is_open() && app.changes == 0U, "the list stays open");
    emp_check(select_app_marked("Bremen") && select_app_active("Berlin"), "the check mark moves, but the ring does not");
    emp_check(emp_select_set_selected(city, EMP_NO_INDEX) == EMP_OK && select_app_marked(NULL), "no item has the mark");
    select_app_key(LV_KEY_ENTER);
    emp_check(has_choice(1), "the user can still select an item");
}

static void check_dialog(void)
{
    start();
    lv_obj_t *dialog = emp_dialog_create(emp_test_screen(), &(emp_dialog_desc_t){.title = "Trip", .dismissible = true});
    lv_obj_t *select = select_app_add(emp_dialog_content(dialog), &app, 0);
    press(LV_KEY_NEXT, 0);
    select_app_key(LV_KEY_ENTER);
    emp_check(is_open() && open_dialogs() == 2U, "the list opens above the dialog");
    select_app_key(LV_KEY_ESC);
    emp_check(!is_open() && open_dialogs() == 1U && lv_obj_has_state(select, LV_STATE_FOCUS_KEY),
              "Escape closes only the list");
    emp_check(emp_test_run(0) == EMP_OK && emp_test_click(select) == EMP_OK, "the list opens again");
    select_app_click("Bonn");
    emp_check(app.changes == 1U && emp_select_selected(select) == 4U && open_dialogs() == 1U, "the user selects an item");
    select_app_key(LV_KEY_ENTER);
    emp_check(is_open(), "the list opens again");
    emp_check(emp_dialog_close(dialog) == EMP_OK && open_dialogs() == 0U && emp_test_run(20) == EMP_OK,
              "the list closes with its dialog");
    lv_group_focus_obj(city);
    select_app_key(LV_KEY_ENTER);
    emp_check(is_open(), "the window has the keyboard again");
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 400, .height = 500}) == EMP_OK, "the test app starts");
    city = select_app_add(emp_test_screen(), &app, 0);
    check_mouse();
    check_cancel();
    check_wheel();
    check_touch();
    check_open_keys();
    check_moves();
    check_select_keys();
    check_close_keys();
    check_letters();
    check_letter_time();
    check_latin();
    check_disabled();
    check_set_selected();
    check_dialog();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops while the list is open");
    return emp_check_exit_code();
}
