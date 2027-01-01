/* The tools that act as a user of the app: they send the same events as SDL3 and the testkit. ADR-0012 has the rules.
 *
 * Each event can run callbacks of the app, and a callback can delete each widget. Thus a tool gets the widget again from its
 * number after each step that can run a callback. */

#include "mcp_private.h"

#include <emp_internal/component_value.h>
#include <emp_internal/input.h>
#include <emp_internal/inspector.h>
#include <empennage/component.h>
#include <empennage/display.h>
#include <empennage/key.h>

#include <stdio.h>
#include <string.h>

enum {
    KEY_NAME_SIZE = 16,
    TEXT_SIZE = 4096, /* bytes */
    FUNCTION_KEYS = 12
};

static const double steps_max = 1000.0; /* The wheel accepts no more steps in one event. */

/* A widget that a user can reach now */
typedef struct target {
    uint32_t number;
    lv_obj_t *widget;
    lv_display_t *display;
    emp_window_t *window;
    lv_point_t center; /* the center of the visible part, in display pixels */
} target_t;

/* --- Can a user reach the widget? --- */

static bool is_in(const lv_obj_t *widget, const lv_obj_t *parent)
{
    while (widget != NULL && widget != parent) {
        widget = lv_obj_get_parent(widget);
    }
    return widget != NULL;
}

static bool is_on_visible_screen(const lv_obj_t *widget, lv_display_t *display)
{
    const lv_obj_t *screen = lv_obj_get_screen(widget);
    return screen == lv_display_get_screen_active(display) || screen == lv_display_get_layer_top(display) ||
           screen == lv_display_get_layer_sys(display);
}

static bool fail_disabled(emp_mcp_call_t *call, uint32_t number)
{
    return emp_mcp_fail(call, "The widget %u is disabled. A user cannot use it now.", (unsigned int)number);
}

/* Checks all that does not depend on the position. */
static bool check_target(emp_mcp_call_t *call, const target_t *target)
{
    const unsigned int number = (unsigned int)target->number;
    if (target->window == NULL) {
        return emp_mcp_fail(call, "The widget %u is not in a window of Empennage.", number);
    }
    if (emp_mcp_is_hidden(target->widget) || !is_on_visible_screen(target->widget, target->display)) {
        return emp_mcp_fail(call, "The widget %u is hidden. It, a widget around it or its screen is not visible.", number);
    }
    lv_obj_t *overlay = emp_component_overlay(target->display);
    if (overlay != NULL && !is_in(target->widget, overlay)) {
        const bool is_dialog = emp_component_role(overlay) == EMP_ROLE_DIALOG;
        return emp_mcp_fail(call, "The widget %u is behind %s. Use the widgets in the widget %u first.", number,
                            is_dialog ? "a dialog" : "an open list", (unsigned int)emp_mcp_number_of(overlay));
    }
    if (lv_obj_has_state(target->widget, LV_STATE_DISABLED)) {
        return fail_disabled(call, target->number);
    }
    if (emp_window_is_pressed(target->window)) {
        return emp_mcp_fail(call, "The user holds a mouse button, a finger or a key in this window now. Try again.");
    }
    return true;
}

static bool fail_deleted(emp_mcp_call_t *call, uint32_t number)
{
    return emp_mcp_fail(call, "The app deleted the widget %u.", (unsigned int)number);
}

/* Reads the argument "widget" and scrolls the widget into view. Returns false and an error if a user cannot reach it. */
static bool find_target(emp_mcp_call_t *call, target_t *target)
{
    lv_obj_t *widget = emp_mcp_read_widget(call, "widget");
    if (widget == NULL) {
        return false;
    }
    lv_display_t *display = lv_obj_get_display(widget);
    *target = (target_t){.number = emp_mcp_number_of(widget), .display = display, .window = emp_window_of_display(display)};
    target->widget = emp_mcp_lay_out(target->number);
    if (target->widget == NULL) {
        return fail_deleted(call, target->number);
    }
    if (!check_target(call, target)) {
        return false;
    }
    lv_obj_scroll_to_view_recursive(target->widget, LV_ANIM_OFF);
    target->widget = emp_mcp_lay_out(target->number);
    if (target->widget == NULL) {
        return fail_deleted(call, target->number);
    }
    lv_area_t area;
    lv_obj_get_coords(target->widget, &area);
    /* LVGL cuts the area at each parent, thus also at the screen, which fills the window. */
    if (!lv_obj_area_is_visible(target->widget, &area)) {
        return emp_mcp_fail(call, "The widget %u is outside of the visible part of the window, and it cannot scroll into view.",
                            (unsigned int)target->number);
    }
    target->center = (lv_point_t){.x = area.x1 + lv_area_get_width(&area) / 2, .y = area.y1 + lv_area_get_height(&area) / 2};
    return true;
}

/* Returns the widget that gets the mouse at the center of the target. It is the target, a part of it, or a widget around it, for
 * example the button around a text. Returns NULL and an error if a different widget is there. */
static lv_obj_t *widget_at_center(emp_mcp_call_t *call, const target_t *target)
{
    lv_obj_t *found = emp_window_widget_at(target->window, target->center);
    if (found == NULL) {
        (void)emp_mcp_fail(call, "The widget %u gets no input from the mouse.", (unsigned int)target->number);
    } else if (!is_in(found, target->widget) && !is_in(target->widget, found)) {
        (void)emp_mcp_fail(call, "The widget %u covers the center of the widget %u.", (unsigned int)emp_mcp_number_of(found),
                           (unsigned int)target->number);
        found = NULL;
    }
    return found;
}

/* --- Events and the answer --- */

static bool send(emp_mcp_call_t *call, const target_t *target, const emp_input_t *input)
{
    const emp_result_t result = emp_window_input(target->window, input);
    return result == EMP_OK || emp_mcp_fail(call, "The app did not accept the input: %s", emp_result_text(result));
}

/* The first event of a pair can close the window. The second one then has no receiver, and this is no error. */
static bool send_release(emp_mcp_call_t *call, const target_t *target, const emp_input_t *input)
{
    return emp_window_of_display(target->display) != target->window || send(call, target, input);
}

static bool move_mouse(emp_mcp_call_t *call, const target_t *target)
{
    return send(call, target, &(emp_input_t){.kind = EMP_INPUT_MOUSE_MOVE, .x = (float)target->center.x,
                                             .y = (float)target->center.y});
}

/* Writes the widget and its new value into the open object. */
static void write_target(emp_json_writer_t *json, const target_t *target)
{
    const lv_obj_t *widget = emp_mcp_widget_of(target->number);
    emp_json_write_key(json, "widget");
    emp_json_write_number(json, target->number);
    if (widget != NULL) {
        const emp_mcp_value_t value = emp_mcp_value_of(widget);
        emp_mcp_write_value(json, &value);
    } else {
        emp_json_write_key(json, "deleted");
        emp_json_write_bool(json, true);
    }
}

static void write_answer(emp_mcp_call_t *call, const target_t *target)
{
    emp_json_writer_t *json = &call->answer->json;
    emp_json_write_object(json);
    write_target(json, target);
    emp_json_write_object_end(json);
}

/* As widget_at_center, but the inspector must be closed. */
static lv_obj_t *widget_at_mouse(emp_mcp_call_t *call, const target_t *target)
{
    if (emp_inspector_is_open(target->display)) {
        (void)emp_mcp_fail(call, "The inspector is open in this window, and it gets the mouse. Ask the developer to close it.");
        return NULL;
    }
    return widget_at_center(call, target);
}

/* Returns true if the visible part of the target is at the old center, where the mouse is. */
static bool is_at_mouse(const target_t *target)
{
    lv_area_t area;
    lv_obj_get_coords(target->widget, &area);
    return lv_obj_area_is_visible(target->widget, &area) && target->center.x >= area.x1 && target->center.x <= area.x2 &&
           target->center.y >= area.y1 && target->center.y <= area.y2;
}

/* Moves the mouse to the target. A hover callback of the app can delete, hide or move the widget, and the next event would then
 * go to a different one. Call the checks of the tool again after this function. */
static bool hover(emp_mcp_call_t *call, target_t *target)
{
    if (!move_mouse(call, target)) {
        return false;
    }
    target->widget = emp_mcp_lay_out(target->number);
    if (target->widget == NULL) {
        return fail_deleted(call, target->number);
    }
    const bool is_in_window = lv_obj_get_display(target->widget) == target->display;
    if (is_in_window && !check_target(call, target)) {
        return false;
    }
    return (is_in_window && is_at_mouse(target)) ||
           emp_mcp_fail(call, "The widget %u moved away from the mouse.", (unsigned int)target->number);
}

/* --- Click --- */

/* A container can have a button in its center. A click there would start an action that the agent did not name. */
static bool check_parts(emp_mcp_call_t *call, const target_t *target, lv_obj_t *clicked)
{
    for (lv_obj_t *part = clicked; part != NULL && part != target->widget; part = lv_obj_get_parent(part)) {
        const emp_role_t role = emp_accessibility_role(part);
        if (role != EMP_ROLE_NONE && role != EMP_ROLE_TEXT) {
            return emp_mcp_fail(call, "The widget %u is in the center of the widget %u. Click that widget if you mean it.",
                                (unsigned int)emp_mcp_number_of(part), (unsigned int)target->number);
        }
    }
    return true;
}

/* Returns false and an error if a click at the center of the target is not a click on the target. */
static bool can_click(emp_mcp_call_t *call, const target_t *target)
{
    lv_obj_t *clicked = widget_at_mouse(call, target);
    if (clicked == NULL) {
        return false;
    }
    if (lv_obj_has_state(clicked, LV_STATE_DISABLED)) {
        return fail_disabled(call, emp_mcp_number_of(clicked));
    }
    return !is_in(clicked, target->widget) || check_parts(call, target, clicked);
}

void emp_mcp_click(emp_mcp_call_t *call)
{
    target_t target;
    if (!find_target(call, &target) || !can_click(call, &target) || !hover(call, &target) || !can_click(call, &target)) {
        return;
    }
    /* LVGL sends the release only to the widget that got the press, also if a callback hides or moves it. */
    if (send(call, &target, &(emp_input_t){.kind = EMP_INPUT_MOUSE_BUTTON, .pressed = true}) &&
        send_release(call, &target, &(emp_input_t){.kind = EMP_INPUT_MOUSE_BUTTON, .pressed = false})) {
        write_answer(call, &target);
    }
}

/* --- Keyboard --- */

typedef struct search {
    const lv_group_t *group;
    lv_obj_t *found;
} search_t;

static bool can_have_focus(const lv_obj_t *widget, const lv_group_t *group)
{
    return lv_obj_get_group(widget) == group && !lv_obj_has_state(widget, LV_STATE_DISABLED);
}

static lv_obj_tree_walk_res_t find_in_group(lv_obj_t *widget, void *user_data)
{
    search_t *search = user_data;
    if (lv_obj_is_hidden(widget)) {
        return LV_OBJ_TREE_WALK_SKIP_CHILDREN;
    }
    if (can_have_focus(widget, search->group)) {
        search->found = widget;
        return LV_OBJ_TREE_WALK_END;
    }
    return LV_OBJ_TREE_WALK_NEXT;
}

/* Returns the widget that gets the keys for the target: the target, a part of the component, for example the list of the tabs,
 * or a widget around the target. Returns NULL if there is none. */
static lv_obj_t *keyboard_widget(const target_t *target, const lv_group_t *group)
{
    search_t search = {.group = group};
    if (group == NULL) {
        return NULL;
    }
    if (can_have_focus(target->widget, group)) {
        return target->widget;
    }
    if (emp_component_role(target->widget) != EMP_ROLE_NONE) {
        lv_obj_tree_walk(target->widget, find_in_group, &search);
    }
    lv_obj_t *place = lv_obj_get_parent(target->widget);
    while (search.found == NULL && place != NULL) {
        search.found = can_have_focus(place, group) ? place : NULL;
        place = lv_obj_get_parent(place);
    }
    return search.found;
}

/* Gives the focus to the target. If the target cannot have it, the result is is_optional. */
static bool focus(emp_mcp_call_t *call, const target_t *target, bool is_optional)
{
    if (emp_component_role(target->widget) == EMP_ROLE_DIALOG) {
        return true; /* The focus stays, thus Enter selects the default button and not the first one. */
    }
    lv_obj_t *widget = keyboard_widget(target, emp_display_focus_group(target->display));
    if (widget == NULL) {
        return is_optional || emp_mcp_fail(call, "The widget %u cannot have the focus of the keyboard.",
                                           (unsigned int)target->number);
    }
    const uint32_t number = emp_mcp_number_of(widget);
    lv_group_focus_obj(widget); /* It has no effect if the widget has the focus. */
    if (emp_mcp_widget_of(target->number) == NULL) {
        return fail_deleted(call, target->number);
    }
    const lv_group_t *group = emp_display_focus_group(target->display);
    widget = emp_mcp_widget_of(number);
    if (widget == NULL || group == NULL || lv_group_get_focused(group) != widget) {
        return emp_mcp_fail(call, "The app moved the focus away from the widget %u.", (unsigned int)target->number);
    }
    return true;
}

/* Returns the key for emp_input_set_key, or 0 for a key that is not in the list. Space and A are characters. */
static uint32_t key_of(const char *name)
{
    static const struct {
        const char *name;
        uint32_t key;
    } keys[] = {
        {"Enter", LV_KEY_ENTER},         {"Escape", LV_KEY_ESC},    {"Tab", LV_KEY_NEXT},
        {"Space", ' '},                  {"Up", LV_KEY_UP},         {"Down", LV_KEY_DOWN},
        {"Left", LV_KEY_LEFT},           {"Right", LV_KEY_RIGHT},   {"Home", LV_KEY_HOME},
        {"End", LV_KEY_END},             {"Delete", LV_KEY_DEL},    {"Backspace", LV_KEY_BACKSPACE},
        {"PageUp", EMP_KEY_PAGE_UP},     {"PageDown", EMP_KEY_PAGE_DOWN},
        {"A", 'a'},                      {"a", 'a'},
    };
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        if (strcmp(name, keys[i].name) == 0) {
            return keys[i].key;
        }
    }
    for (uint32_t i = 0; i < FUNCTION_KEYS; i++) {
        char text[KEY_NAME_SIZE];
        (void)snprintf(text, sizeof(text), "F%u", (unsigned int)i + 1U);
        if (strcmp(name, text) == 0) {
            return (uint32_t)EMP_KEY_F1 + i * 0x100U;
        }
    }
    return 0;
}

/* Reads the key and the modifiers. Returns false after an error. No tool uses the clipboard (ADR-0012). */
static bool read_key(emp_mcp_call_t *call, emp_input_t *input)
{
    char name[KEY_NAME_SIZE];
    *input = (emp_input_t){.pressed = true};
    if (!emp_mcp_read_text(call, "key", name, sizeof(name))) {
        return false;
    }
    const uint32_t key = key_of(name);
    const uint32_t modifiers = (emp_mcp_read_bool(call, "shift") ? (uint32_t)EMP_MODIFIER_SHIFT : 0U) |
                               (emp_mcp_read_bool(call, "control") ? (uint32_t)EMP_MODIFIER_CONTROL : 0U) |
                               (emp_mcp_read_bool(call, "alt") ? (uint32_t)EMP_MODIFIER_ALT : 0U);
    if ((modifiers & (uint32_t)EMP_MODIFIER_CONTROL) != 0U && strlen(name) == 1U && strchr("CXVcxv", name[0]) != NULL) {
        return emp_mcp_fail(call, "No tool uses the clipboard. Read a text with get_widget_tree and write it with type_text.");
    }
    if (key == 0U) {
        return emp_mcp_fail(call, "There is no key \"%s\". The keys are Enter, Escape, Tab, Space, Backspace, Delete, Up, Down, "
                                  "Left, Right, Home, End, PageUp, PageDown, F1 to F12, and A with control. For characters, use "
                                  "type_text.", name);
    }
    if (key == ' ' && (modifiers & ~(uint32_t)EMP_MODIFIER_SHIFT) == 0U) {
        input->kind = EMP_INPUT_TEXT; /* A window gets the character of the key. */
        input->text = " ";
        input->modifiers = modifiers;
        return true;
    }
    return emp_input_set_key(input, key, modifiers) ||
           emp_mcp_fail(call, "A window ignores the key \"%s\" with these modifiers. For characters, use type_text.", name);
}

void emp_mcp_press_key(emp_mcp_call_t *call)
{
    emp_input_t input;
    target_t target;
    if (!read_key(call, &input) || !find_target(call, &target)) {
        return;
    }
    /* A dialog closes with Escape also if no widget has the focus. */
    const bool needs_focus = input.key != LV_KEY_ESC && input.key != LV_KEY_NEXT;
    if (!focus(call, &target, !needs_focus) || !send(call, &target, &input)) {
        return;
    }
    input.pressed = false;
    if (input.kind != EMP_INPUT_KEY || send_release(call, &target, &input)) {
        write_answer(call, &target);
    }
}

void emp_mcp_type_text(emp_mcp_call_t *call)
{
    char text[TEXT_SIZE];
    target_t target;
    if (!emp_mcp_read_text(call, "text", text, sizeof(text)) || !find_target(call, &target)) {
        return;
    }
    if (emp_mcp_value_of(target.widget).is_read_only) {
        (void)emp_mcp_fail(call, "The widget %u is read-only. A user cannot change its text.", (unsigned int)target.number);
        return;
    }
    if (focus(call, &target, false) && send(call, &target, &(emp_input_t){.kind = EMP_INPUT_TEXT, .text = text})) {
        write_answer(call, &target);
    }
}

/* --- Scroll --- */

/* Returns how far the widget and all widgets around it scrolled together. */
static lv_point_t scroll_position(uint32_t number)
{
    lv_point_t position = {0};
    for (const lv_obj_t *place = emp_mcp_widget_of(number); place != NULL; place = lv_obj_get_parent(place)) {
        position.x += lv_obj_get_scroll_x(place);
        position.y += lv_obj_get_scroll_y(place);
    }
    return position;
}

static float read_steps(emp_mcp_call_t *call, const char *name)
{
    const double steps = emp_mcp_read_number(call, name, 0.0);
    return (float)LV_CLAMP(-steps_max, steps, steps_max);
}

void emp_mcp_scroll(emp_mcp_call_t *call)
{
    /* A positive step of the wheel is up. */
    const emp_input_t wheel = {.kind = EMP_INPUT_MOUSE_WHEEL, .x = read_steps(call, "right"), .y = -read_steps(call, "down")};
    if (wheel.x == 0.0f && wheel.y == 0.0f) {
        (void)emp_mcp_fail(call, "Set the argument \"down\" or \"right\" to a number that is not 0.");
        return;
    }
    target_t target;
    if (!find_target(call, &target) || widget_at_mouse(call, &target) == NULL || !hover(call, &target)) {
        return;
    }
    lv_obj_t *place = widget_at_mouse(call, &target);
    if (place == NULL) {
        return;
    }
    const uint32_t number = emp_mcp_number_of(place);
    const lv_point_t before = scroll_position(number);
    if (!send(call, &target, &wheel)) {
        return;
    }
    const bool exists = emp_mcp_widget_of(number) != NULL;
    const lv_point_t after = exists ? scroll_position(number) : before;
    const float scale = emp_display_scale(target.display);
    emp_json_writer_t *json = &call->answer->json;
    emp_json_write_object(json);
    write_target(json, &target);
    emp_json_write_key(json, "scrolled_down");
    emp_json_write_number(json, (double)((float)(after.y - before.y) / scale));
    emp_json_write_key(json, "scrolled_right");
    emp_json_write_number(json, (double)((float)(after.x - before.x) / scale));
    emp_json_write_object_end(json);
}
