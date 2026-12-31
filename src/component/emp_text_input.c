/* The text input component: its styles, its events and the public functions. The base is a plain widget and not
 * lv_textarea, because the keyboard cannot select text in lv_textarea and its cursor uses an endless animation. */

#include "text_input_private.h"

#include <emp_internal/component_value.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <empennage/clipboard.h>
#include <empennage/key.h>
#include <empennage/text_input.h>

#include <string.h>

static void release(void *data)
{
    text_input_t *input = data;
    emp_text_view_release(input);
    emp_text_block_release(input->content.block);
    emp_text_block_release(input->placeholder.block);
}

static const emp_component_type_t text_input_type = {
    .name = "text input",
    .role = EMP_ROLE_TEXT_INPUT,
    .focusable = true,
    .needs_name = true,
    .data_size = sizeof(text_input_t),
    .create = lv_obj_create,
    .release = release,
};

/* --- Styles --- */

static const emp_style_t base_style = {
    .name = "text input",
    .w = EMP_FULL, .min_w = EMP_TARGET_MIN, .min_h = EMP_TARGET_MIN,
    .radius = EMP_RADIUS_MD, .transition = EMP_TRANSITION_COLORS,
    .bg = EMP_TRANSPARENT, .text_color = EMP_FOREGROUND, .border = 1, .border_color = EMP_INPUT,
    .hover = {.bg = EMP_ACCENT, .bg.mix = 5, .border_color = EMP_INPUT, .border_color.mix = 30},
    /* While the user types, the mouse is often still above the text input. */
    .focus = {.bg = EMP_TRANSPARENT},
    .pressed = {.bg = EMP_TRANSPARENT, .border_color = EMP_INPUT, .border_color.mix = 60},
    .disabled = {.bg = EMP_MUTED, .bg.opacity = 50, .text_color = EMP_FOREGROUND, .text_color.opacity = 50,
                 .border_color = EMP_INPUT, .border_color.opacity = 50},
};

/* A flat area. Only the color of the border changes below the mouse. */
static const emp_style_t read_only_style = {
    .name = "text input read-only",
    .bg = EMP_MUTED, .border_color = EMP_BORDER,
    .hover = {.bg = EMP_MUTED},
    .focus = {.bg = EMP_MUTED},
    .pressed = {.bg = EMP_MUTED},
};

/* It is the last style, thus it sets each block in which a different style can set the border. */
static const emp_style_t error_style = {
    .name = "text input error",
    .border_color = EMP_DANGER,
    .hover = {.border_color = EMP_DANGER, .border_color.mix = 15},
    .focus = {.border_color = EMP_DANGER, .outline_color = EMP_DANGER},
    .pressed = {.border_color = EMP_DANGER, .border_color.mix = 30},
    .disabled = {.border_color = EMP_DANGER, .border_color.opacity = 50},
};

static const emp_style_t size_styles[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "text input sm", .h = EMP_COMPONENT_HEIGHT_SM, .pad_x = 2.5f, .text_size = EMP_TEXT_SM},
    [EMP_SIZE_MD] = {.name = "text input md", .h = EMP_COMPONENT_HEIGHT_MD, .pad_x = 3, .text_size = EMP_TEXT_SM},
    [EMP_SIZE_LG] = {.name = "text input lg", .h = EMP_COMPONENT_HEIGHT_LG, .pad_x = 4, .text_size = EMP_TEXT_BASE},
};

static emp_result_t show_error(lv_obj_t *widget, text_input_t *input, bool error)
{
    if (input->error == error) {
        return EMP_OK;
    }
    const emp_result_t result = error ? emp_style_apply(widget, &error_style) : emp_style_remove(widget, &error_style);
    if (result == EMP_OK) {
        input->error = error;
    }
    return result;
}

/* --- Call the app --- */

/* The callback can change the text or delete the text input. The text of the callback stays valid until the callback
 * returns, and nothing reads the widget or its data after it. */
static void call_app(lv_obj_t *widget, const text_input_t *input,
                     void (*callback)(lv_obj_t *input, const char *text, void *user_data))
{
    if (callback == NULL) {
        return;
    }
    emp_text_block_t *text = emp_content_hold(&input->content);
    callback(widget, emp_text_block_text(text), input->component.user_data);
    emp_text_block_release(text);
}

/* --- Clipboard --- */

static emp_result_t copy_selection(const emp_content_t *content)
{
    size_t start = 0;
    size_t end = 0;
    emp_content_selection(content, &start, &end);
    if (start == end) {
        return EMP_OK; /* The clipboard keeps its text. */
    }
    char *text = emp_alloc(end - start + 1U);
    if (text == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    (void)memcpy(text, emp_content_text(content) + start, end - start);
    text[end - start] = '\0';
    const emp_result_t result = emp_clipboard_set_text(text);
    emp_free(text);
    return result;
}

/* The text stays if the clipboard does not accept it. */
static emp_result_t cut_selection(emp_content_t *content)
{
    if (!emp_content_has_selection(content)) {
        return EMP_OK;
    }
    const emp_result_t result = copy_selection(content);
    return result == EMP_OK ? emp_content_erase(content, false) : result;
}

static emp_result_t paste(emp_content_t *content)
{
    size_t length = 0;
    emp_result_t result = emp_clipboard_text(NULL, 0, &length);
    if (result != EMP_OK || length == 0U) {
        return result;
    }
    char *text = emp_alloc(length + 1U);
    if (text == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    result = emp_clipboard_text(text, length + 1U, NULL);
    if (result == EMP_OK) {
        result = emp_content_insert(content, text);
    }
    emp_free(text);
    return result;
}

/* --- Keyboard --- */

static emp_result_t type_character(emp_content_t *content, uint32_t key)
{
    /* The codes of the other keys are control characters, or their lowest 8 bits are 0. */
    const uint32_t first = key & 0xFFU;
    if (first < 0x20U || first == (uint32_t)LV_KEY_DEL) {
        return EMP_OK;
    }
    const char text[] = {(char)(uint8_t)first, (char)(uint8_t)((key >> 8U) & 0xFFU),
                         (char)(uint8_t)((key >> 16U) & 0xFFU), (char)(uint8_t)((key >> 24U) & 0xFFU), '\0'};
    return emp_content_insert(content, text);
}

static emp_result_t edit_with_key(emp_content_t *content, uint32_t key)
{
    switch (key) {
    case LV_KEY_BACKSPACE:
        return emp_content_erase(content, false);
    case LV_KEY_DEL:
        return emp_content_erase(content, true);
    case EMP_KEY_CUT:
        return cut_selection(content);
    case EMP_KEY_PASTE:
        return paste(content);
    default:
        return type_character(content, key);
    }
}

/* Moves the cursor or changes the selection. Returns false if the key does something else. */
static bool move_with_key(emp_content_t *content, uint32_t key)
{
    const bool extend = (emp_key_modifiers() & (uint32_t)EMP_MODIFIER_SHIFT) != 0U;
    const bool leave_selection = !extend && emp_content_has_selection(content);
    size_t start = 0;
    size_t end = 0;
    emp_content_selection(content, &start, &end);
    switch (key) {
    case LV_KEY_LEFT:
        emp_content_move(content, leave_selection ? start : emp_content_previous(content, content->cursor), extend);
        return true;
    case LV_KEY_RIGHT:
        emp_content_move(content, leave_selection ? end : emp_content_next(content, content->cursor), extend);
        return true;
    case LV_KEY_HOME:
        emp_content_move(content, 0, extend);
        return true;
    case LV_KEY_END:
        emp_content_move(content, content->length, extend);
        return true;
    case EMP_KEY_SELECT_ALL:
        emp_content_move(content, 0, false);
        emp_content_move(content, content->length, true);
        return true;
    default:
        return false;
    }
}

static void handle_key(lv_event_t *event)
{
    text_input_t *input = lv_event_get_user_data(event);
    lv_obj_t *widget = lv_event_get_current_target_obj(event);
    const uint32_t key = lv_event_get_key(event);
    if (key == LV_KEY_ENTER) {
        if (!emp_key_is_repeated()) {
            call_app(widget, input, input->on_submit); /* The last step */
        }
        return;
    }
    if (move_with_key(&input->content, key)) {
        emp_text_view_refresh(input);
        return;
    }
    const uint32_t old_changes = input->content.changes;
    emp_result_t result = EMP_OK;
    if (key == EMP_KEY_COPY) {
        result = copy_selection(&input->content);
    } else if (!input->read_only) {
        result = edit_with_key(&input->content, key);
    }
    if (result != EMP_OK) {
        emp_log(EMP_LOG_ERROR, "The text input cannot handle a key: %s.", emp_result_text(result));
    }
    if (input->content.changes != old_changes) {
        emp_text_view_refresh(input);
        call_app(widget, input, input->on_change); /* The last step */
    }
}

bool emp_text_input_uses_enter(const lv_obj_t *widget)
{
    const text_input_t *input = emp_component_event_data(widget, handle_key);
    return input == NULL || input->on_submit != NULL;
}

/* --- Mouse and focus --- */

/* A press moves the cursor, and a move with the pressed button selects. Enter also sends LV_EVENT_PRESSED. */
static void handle_press(lv_event_t *event)
{
    text_input_t *input = lv_event_get_user_data(event);
    const lv_indev_t *device = lv_event_get_indev(event);
    if (device == NULL || lv_indev_get_type(device) != LV_INDEV_TYPE_POINTER) {
        return;
    }
    const bool is_move = lv_event_get_code(event) == LV_EVENT_PRESSING;
    if (is_move && !lv_obj_has_state(lv_event_get_current_target_obj(event), LV_STATE_PRESSED)) {
        return; /* The press started on a different widget. */
    }
    lv_point_t point;
    lv_indev_get_point(device, &point);
    const bool extend = is_move || (emp_key_modifiers() & (uint32_t)EMP_MODIFIER_SHIFT) != 0U;
    const size_t old_cursor = input->content.cursor;
    emp_content_move(&input->content, emp_text_view_position(input, point.x), extend);
    /* LVGL sends LV_EVENT_PRESSING also while the mouse does not move. */
    if (!is_move || old_cursor != input->content.cursor) {
        emp_text_view_refresh(input);
    }
}

static void handle_focus(lv_event_t *event)
{
    const bool focused = lv_event_get_code(event) == LV_EVENT_FOCUSED;
    if (focused) {
        /* A text input shows its ring also after a click, as :focus-visible of CSS. */
        lv_obj_set_focus_key(lv_event_get_current_target_obj(event), true);
    }
    emp_text_view_set_focus(lv_event_get_user_data(event), focused);
}

static emp_result_t add_events(lv_obj_t *widget, text_input_t *input)
{
    static const emp_component_event_t events[] = {
        {handle_key, (uint32_t)LV_EVENT_KEY | (uint32_t)LV_EVENT_PREPROCESS},
        {handle_press, LV_EVENT_PRESSED},
        {handle_press, LV_EVENT_PRESSING},
        {handle_focus, LV_EVENT_FOCUSED},
        {handle_focus, LV_EVENT_DEFOCUSED},
    };
    /* A drag selects text. It does not scroll a parent. */
    lv_obj_set_scroll_chain(widget, false);
    return emp_component_add_events(widget, events, sizeof(events) / sizeof(events[0]), input);
}

/* --- Create --- */

static emp_result_t set_content(emp_content_t *content, const char *text)
{
    const emp_result_t result = emp_content_set(content, text != NULL ? text : "");
    if (result == EMP_ERROR_LIMIT_REACHED) {
        emp_log(EMP_LOG_ERROR, "The text of a text input has more characters than max_length, which is %u.",
                (unsigned int)content->max_length);
    }
    return result;
}

static emp_result_t set_styles(lv_obj_t *widget, text_input_t *input, const emp_text_input_desc_t *desc)
{
    const emp_style_t *styles[3] = {&base_style, &size_styles[desc->size]};
    size_t count = 2;
    if (desc->read_only) {
        styles[count] = &read_only_style;
        count++;
    }
    const emp_result_t result = emp_component_set_styles(widget, &text_input_type, styles, count, desc->style);
    return result == EMP_OK ? show_error(widget, input, desc->error) : result;
}

static emp_result_t set_up(lv_obj_t *widget, text_input_t *input, const emp_text_input_desc_t *desc)
{
    input->on_change = desc->on_change;
    input->on_submit = desc->on_submit;
    input->read_only = desc->read_only;
    input->content.max_length = desc->max_length;
    emp_result_t result = set_styles(widget, input, desc);
    if (result == EMP_OK) {
        result = set_content(&input->content, desc->text);
    }
    if (result == EMP_OK) {
        result = set_content(&input->placeholder, desc->placeholder);
    }
    if (result == EMP_OK) {
        result = emp_text_view_create(widget, input);
    }
    return result == EMP_OK ? add_events(widget, input) : result;
}

lv_obj_t *emp_text_input_create(lv_obj_t *parent, const emp_text_input_desc_t *desc)
{
    const emp_text_input_desc_t used = desc != NULL ? *desc : (emp_text_input_desc_t){0};
    emp_result_t result = emp_component_check(&text_input_type, parent);
    if (result == EMP_OK) {
        result = emp_component_check_enum(&text_input_type, "size", (uint32_t)used.size, EMP_SIZE_COUNT);
    }
    if (result != EMP_OK) {
        return emp_component_fail(result);
    }
    lv_obj_t *widget = emp_component_create(&text_input_type, parent);
    if (widget == NULL) {
        return NULL;
    }
    text_input_t *input = emp_component_data(widget, &text_input_type);
    result = set_up(widget, input, &used);
    /* The content is not the name, because the user changes it. */
    const emp_component_desc_t common = {
        .accessible_name = used.accessible_name != NULL ? used.accessible_name : emp_content_text(&input->placeholder),
        .user_data = used.user_data,
        .disabled = used.disabled,
    };
    return emp_component_finish(widget, &common, result);
}

/* --- Change --- */

emp_result_t emp_text_input_set_text(lv_obj_t *input, const char *text)
{
    text_input_t *data = emp_component_data(input, &text_input_type);
    if (data == NULL) {
        return emp_component_data_error();
    }
    const emp_result_t result = set_content(&data->content, text);
    if (result == EMP_OK) {
        emp_text_view_refresh(data);
    }
    return result;
}

const char *emp_text_input_text(const lv_obj_t *input)
{
    const text_input_t *data = emp_component_data(input, &text_input_type);
    return data != NULL ? emp_content_text(&data->content) : "";
}

emp_result_t emp_text_input_set_error(lv_obj_t *input, bool error)
{
    text_input_t *data = emp_component_data(input, &text_input_type);
    return data != NULL ? show_error(input, data, error) : emp_component_data_error();
}

/* --- For the MCP server --- */

bool emp_text_input_is_read_only(const lv_obj_t *input)
{
    const text_input_t *data = emp_component_data(input, &text_input_type);
    return data != NULL && data->read_only;
}

bool emp_text_input_has_error(const lv_obj_t *input)
{
    const text_input_t *data = emp_component_data(input, &text_input_type);
    return data != NULL && data->error;
}
