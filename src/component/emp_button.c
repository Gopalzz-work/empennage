/* The button component. It is the pattern for all components: docs/components.md describes each step. */

#include "component_private.h"

#include <empennage/button.h>

typedef struct button {
    emp_component_t component;
    void (*on_click)(lv_obj_t *button, void *user_data);
} button_t;

static const emp_component_type_t button_type = {
    .name = "button",
    .role = EMP_ROLE_BUTTON,
    .focusable = true,
    .needs_name = true,
    .data_size = sizeof(button_t),
    .create = lv_obj_create,
};

/* --- Styles --- */

static const emp_style_t base_style = {
    .name = "button",
    .flow = EMP_ROW, .justify = EMP_CENTER, .items = EMP_CENTER, .gap = 2,
    .w = EMP_FIT, .min_w = EMP_TARGET_MIN, .min_h = EMP_TARGET_MIN,
    .radius = EMP_RADIUS_MD, .weight = EMP_WEIGHT_MEDIUM, .transition = EMP_TRANSITION_COLORS,
};

/* A disabled button uses the opacity of its colors and not the field opacity, because LVGL then draws the button into a
 * separate image first. It also sets the background again: a disabled button can have the hover state. */
static const emp_style_t variant_styles[] = {
    [EMP_BUTTON_PRIMARY] = {
        .name = "button primary",
        .bg = EMP_PRIMARY, .text_color = EMP_PRIMARY_FOREGROUND,
        .hover = {.bg = EMP_PRIMARY, .bg.mix = 15},
        .pressed = {.bg = EMP_PRIMARY, .bg.mix = 30},
        .disabled = {.bg = EMP_PRIMARY, .bg.opacity = 50},
    },
    [EMP_BUTTON_SECONDARY] = {
        .name = "button secondary",
        .bg = EMP_SECONDARY, .text_color = EMP_SECONDARY_FOREGROUND,
        .hover = {.bg = EMP_SECONDARY, .bg.mix = 10},
        .pressed = {.bg = EMP_SECONDARY, .bg.mix = 20},
        .disabled = {.bg = EMP_SECONDARY, .bg.opacity = 50,
                     .text_color = EMP_SECONDARY_FOREGROUND, .text_color.opacity = 50},
    },
    [EMP_BUTTON_OUTLINE] = {
        .name = "button outline",
        .bg = EMP_TRANSPARENT, .text_color = EMP_FOREGROUND, .border = 1, .border_color = EMP_INPUT,
        .hover = {.bg = EMP_ACCENT, .bg.mix = 5, .text_color = EMP_ACCENT_FOREGROUND},
        .pressed = {.bg = EMP_ACCENT, .bg.mix = 15, .text_color = EMP_ACCENT_FOREGROUND},
        .disabled = {.bg = EMP_TRANSPARENT, .text_color = EMP_FOREGROUND, .text_color.opacity = 50,
                     .border_color = EMP_INPUT, .border_color.opacity = 50},
    },
    [EMP_BUTTON_GHOST] = {
        .name = "button ghost",
        .bg = EMP_TRANSPARENT, .text_color = EMP_FOREGROUND,
        .hover = {.bg = EMP_ACCENT, .bg.mix = 5, .text_color = EMP_ACCENT_FOREGROUND},
        .pressed = {.bg = EMP_ACCENT, .bg.mix = 15, .text_color = EMP_ACCENT_FOREGROUND},
        .disabled = {.bg = EMP_TRANSPARENT, .text_color = EMP_FOREGROUND, .text_color.opacity = 50},
    },
    [EMP_BUTTON_DANGER] = {
        .name = "button danger",
        .bg = EMP_DANGER, .text_color = EMP_DANGER_FOREGROUND,
        .hover = {.bg = EMP_DANGER, .bg.mix = 15},
        .pressed = {.bg = EMP_DANGER, .bg.mix = 30},
        .disabled = {.bg = EMP_DANGER, .bg.opacity = 50},
    },
};

enum { VARIANT_COUNT = sizeof(variant_styles) / sizeof(variant_styles[0]) };

/* A button without a text is a square, or wider if it has children. */
static const emp_style_t size_styles[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "button sm", .h = EMP_COMPONENT_HEIGHT_SM, .min_w = EMP_COMPONENT_HEIGHT_SM, .pad_x = 3,
                     .text_size = EMP_TEXT_SM},
    [EMP_SIZE_MD] = {.name = "button md", .h = EMP_COMPONENT_HEIGHT_MD, .min_w = EMP_COMPONENT_HEIGHT_MD, .pad_x = 4,
                     .text_size = EMP_TEXT_SM},
    [EMP_SIZE_LG] = {.name = "button lg", .h = EMP_COMPONENT_HEIGHT_LG, .min_w = EMP_COMPONENT_HEIGHT_LG, .pad_x = 5,
                     .text_size = EMP_TEXT_BASE},
};

/* --- Behavior --- */

static void click(lv_event_t *event)
{
    const button_t *button = lv_event_get_user_data(event);
    if (button->on_click != NULL) {
        /* The app can delete the button here, thus this is the last step. */
        button->on_click(lv_event_get_current_target_obj(event), button->component.user_data);
    }
}

/* --- Create --- */

static emp_result_t check(lv_obj_t *parent, const emp_button_desc_t *desc)
{
    emp_result_t result = emp_component_check(&button_type, parent);
    if (result == EMP_OK) {
        result = emp_component_check_enum(&button_type, "variant", (uint32_t)desc->variant, VARIANT_COUNT);
    }
    if (result == EMP_OK) {
        result = emp_component_check_enum(&button_type, "size", (uint32_t)desc->size, EMP_SIZE_COUNT);
    }
    return result;
}

static emp_result_t set_up(lv_obj_t *widget, const emp_button_desc_t *desc)
{
    const emp_style_t *const styles[] = {&base_style, &variant_styles[desc->variant], &size_styles[desc->size]};
    button_t *button = emp_component_data(widget, &button_type);
    button->on_click = desc->on_click;
    emp_result_t result = emp_component_set_styles(widget, &button_type, styles, 3, desc->style);
    if (result == EMP_OK) {
        result = emp_component_set_text(widget, &button->component, desc->text);
    }
    return result == EMP_OK ? emp_component_on_click(widget, click, button) : result;
}

lv_obj_t *emp_button_create(lv_obj_t *parent, const emp_button_desc_t *desc)
{
    const emp_button_desc_t used = desc != NULL ? *desc : (emp_button_desc_t){0};
    const emp_result_t result = check(parent, &used);
    if (result != EMP_OK) {
        return emp_component_fail(result);
    }
    lv_obj_t *widget = emp_component_create(&button_type, parent);
    if (widget == NULL) {
        return NULL;
    }
    const emp_component_desc_t common = {
        .accessible_name = used.accessible_name,
        .user_data = used.user_data,
        .disabled = used.disabled,
    };
    return emp_component_finish(widget, &common, set_up(widget, &used));
}

/* --- Change --- */

emp_result_t emp_button_set_text(lv_obj_t *button, const char *text)
{
    button_t *data = emp_component_data(button, &button_type);
    return data != NULL ? emp_component_set_text(button, &data->component, text) : emp_component_data_error();
}
