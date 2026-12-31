/* Input for the selected window. The test uses logical pixels, and the platform module uses display pixels. */

#include "test_app_private.h"

#include <emp_internal/log.h>
#include <empennage/display.h>
#include <empennage/key.h>
#include <empennage/testkit.h>

#include <stddef.h>
#include <stdio.h>

/* Sends an event with a position in logical pixels. */
static emp_result_t send_at(emp_input_t input, float x, float y)
{
    const float scale = emp_display_scale(emp_test_display());
    input.x = x * scale;
    input.y = y * scale;
    return emp_test_send(&input);
}

emp_result_t emp_test_mouse_move(float x, float y)
{
    return send_at((emp_input_t){.kind = EMP_INPUT_MOUSE_MOVE}, x, y);
}

emp_result_t emp_test_mouse_button(bool pressed)
{
    return emp_test_send(&(emp_input_t){.kind = EMP_INPUT_MOUSE_BUTTON, .pressed = pressed});
}

emp_result_t emp_test_mouse_wheel(float steps)
{
    return emp_test_send(&(emp_input_t){.kind = EMP_INPUT_MOUSE_WHEEL, .y = steps});
}

emp_result_t emp_test_click(lv_obj_t *widget)
{
    lv_display_t *display = emp_test_display();
    if (widget == NULL || display == NULL || lv_obj_get_display(widget) != display) {
        emp_log(EMP_LOG_ERROR, "emp_test_click needs a widget in the selected window.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    lv_obj_update_layout(widget);
    lv_area_t area;
    lv_obj_get_coords(widget, &area);
    const int32_t x = area.x1 + lv_area_get_width(&area) / 2;
    const int32_t y = area.y1 + lv_area_get_height(&area) / 2;
    if (x < 0 || y < 0 || x >= lv_display_get_horizontal_resolution(display) ||
        y >= lv_display_get_vertical_resolution(display)) {
        emp_log(EMP_LOG_ERROR, "emp_test_click cannot move the mouse to (%d, %d), because this is outside the window.", (int)x,
                (int)y);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    emp_result_t result =
        emp_test_send(&(emp_input_t){.kind = EMP_INPUT_MOUSE_MOVE, .x = (float)x, .y = (float)y});
    if (result == EMP_OK) {
        result = emp_test_mouse_button(true);
    }
    return result == EMP_OK ? emp_test_mouse_button(false) : result;
}

emp_result_t emp_test_touch(uint32_t finger, bool pressed, float x, float y)
{
    return send_at((emp_input_t){.kind = EMP_INPUT_TOUCH, .contact = finger, .pressed = pressed}, x, y);
}

/* The message names the key as a user does, for example Ctrl+S. */
static void log_ignored_key(const emp_input_t *input)
{
    char name[16];
    if (input->key == ' ') {
        (void)snprintf(name, sizeof(name), "Space");
    } else if (input->key > ' ' && input->key < LV_KEY_DEL) {
        const bool is_letter = input->key >= 'a' && input->key <= 'z';
        (void)snprintf(name, sizeof(name), "%c", (int)(is_letter ? input->key - 'a' + 'A' : input->key));
    } else {
        (void)snprintf(name, sizeof(name), "0x%X", (unsigned int)input->key);
    }
    emp_log(EMP_LOG_ERROR, "A window ignores the key %s%s%s%s. For a character, use emp_test_text.",
            (input->modifiers & EMP_MODIFIER_CONTROL) != 0U ? "Ctrl+" : "",
            (input->modifiers & EMP_MODIFIER_ALT) != 0U ? "Alt+" : "",
            (input->modifiers & EMP_MODIFIER_SHIFT) != 0U ? "Shift+" : "", name);
}

emp_result_t emp_test_key(uint32_t key, uint32_t modifiers)
{
    emp_input_t input = {.pressed = true};
    if (!emp_input_set_key(&input, key, modifiers)) {
        log_ignored_key(&input);
        return EMP_ERROR_NOT_SUPPORTED;
    }
    const emp_result_t result = emp_test_send(&input);
    if (result != EMP_OK) {
        return result;
    }
    input.pressed = false;
    return emp_test_send(&input);
}

emp_result_t emp_test_text(const char *text)
{
    return emp_test_send(&(emp_input_t){.kind = EMP_INPUT_TEXT, .text = text});
}

emp_result_t emp_test_hold_text(const char *character, uint32_t repeats)
{
    emp_result_t result = emp_test_text(character);
    for (uint32_t i = 0; i < repeats && result == EMP_OK; i++) {
        result = emp_test_send(&(emp_input_t){.kind = EMP_INPUT_TEXT, .text = character, .repeated = true});
    }
    return result;
}
