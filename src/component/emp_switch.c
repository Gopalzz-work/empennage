/* The switch component. toggle_private.h has its behavior. */

#include "toggle_private.h"

#include <empennage/switch.h>

static const emp_component_type_t switch_type = {
    .name = "switch",
    .role = EMP_ROLE_SWITCH,
    .focusable = true,
    .needs_name = true,
    .data_size = sizeof(emp_toggle_t),
    .create = lv_obj_create,
    .release = emp_toggle_release,
};

/* --- Styles --- */

/* The knob is at the left for off and at the right for on. */
static const emp_style_t off_style = {
    .name = "switch off",
    .flow = EMP_ROW, .justify = EMP_START, .items = EMP_CENTER, .pad = 0.75,
    .radius = EMP_RADIUS_FULL, .transition = EMP_TRANSITION_COLORS,
    .bg = EMP_TRANSPARENT, .border = 1, .border_color = EMP_INPUT,
    .hover = {.bg = EMP_ACCENT, .bg.mix = 5},
    .pressed = {.bg = EMP_ACCENT, .bg.mix = 15},
    .disabled = {.bg = EMP_TRANSPARENT, .border_color = EMP_INPUT, .border_color.opacity = 50},
};

/* The padding is 4 logical pixels, because this track has no border. */
static const emp_style_t on_style = {
    .name = "switch on",
    .flow = EMP_ROW, .justify = EMP_END, .items = EMP_CENTER, .pad = 1,
    .radius = EMP_RADIUS_FULL, .transition = EMP_TRANSITION_COLORS,
    .bg = EMP_PRIMARY,
    .hover = {.bg = EMP_PRIMARY, .bg.mix = 15},
    .pressed = {.bg = EMP_PRIMARY, .bg.mix = 30},
    .disabled = {.bg = EMP_PRIMARY, .bg.opacity = 50},
};

/* This color is visible on the hover and pressed colors in both themes. */
static const emp_style_t off_knob_style = {
    .name = "switch knob off",
    .radius = EMP_RADIUS_FULL, .transition = EMP_TRANSITION_COLORS, .bg = EMP_MUTED_FOREGROUND,
    .disabled = {.bg = EMP_MUTED_FOREGROUND, .bg.opacity = 50},
};

static const emp_style_t on_knob_style = {
    .name = "switch knob on",
    .radius = EMP_RADIUS_FULL, .bg = EMP_PRIMARY_FOREGROUND,
};

static const emp_style_t track_sizes[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "switch sm", .w = 7, .h = 4},
    [EMP_SIZE_MD] = {.name = "switch md", .w = 9, .h = 5},
    [EMP_SIZE_LG] = {.name = "switch lg", .w = 11, .h = 6},
};

static const emp_style_t knob_sizes[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "switch knob sm", .w = 2, .h = 2},
    [EMP_SIZE_MD] = {.name = "switch knob md", .w = 3, .h = 3},
    [EMP_SIZE_LG] = {.name = "switch knob lg", .w = 4, .h = 4},
};

static const emp_toggle_look_t switch_look = {
    .off = {.box = &off_style, .mark = &off_knob_style},
    .on = {.box = &on_style, .mark = &on_knob_style},
    .box_sizes = track_sizes,
    .mark_sizes = knob_sizes,
};

/* --- Functions --- */

lv_obj_t *emp_switch_create(lv_obj_t *parent, const emp_switch_desc_t *desc)
{
    const emp_switch_desc_t used = desc != NULL ? *desc : (emp_switch_desc_t){0};
    const emp_toggle_desc_t toggle = {
        .text = used.text,
        .size = used.size,
        .on = used.on,
        .on_change = used.on_change,
        .style = used.style,
        .box_style = used.track_style,
        .on_box_style = used.on_track_style,
        .mark_style = used.knob_style,
        .common = {
            .accessible_name = used.accessible_name,
            .user_data = used.user_data,
            .disabled = used.disabled,
        },
    };
    return emp_toggle_create(&switch_type, &switch_look, parent, &toggle);
}

emp_result_t emp_switch_set_on(lv_obj_t *switch_object, bool on)
{
    return emp_toggle_set(switch_object, &switch_type, on);
}

bool emp_switch_is_on(const lv_obj_t *switch_object)
{
    return emp_toggle_is_on(switch_object, &switch_type);
}
