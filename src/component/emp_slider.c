/* The slider component. LVGL has a slider, but it has whole numbers only, moves only after 10 pixels, and uses its memory
 * after a callback deletes it. Thus this file draws and moves the slider itself. */

#include "component_private.h"
#include "slider_range.h"

#include <emp_internal/log.h>
#include <empennage/key.h>
#include <empennage/slider.h>
#include <math.h>

typedef struct slider {
    emp_component_t component;
    emp_slider_range_t range;
    double index;     /* the step of the value */
    int32_t last_x;   /* the last position of the mouse or the finger in a drag */
    bool uncommitted; /* The user changed the value, and on_commit did not run. */
    emp_slider_fn_t on_change;
    emp_slider_fn_t on_commit;
} slider_t;

static const emp_component_type_t slider_type = {
    .name = "slider",
    .role = EMP_ROLE_SLIDER,
    .focusable = true,
    .needs_name = true,
    .data_size = sizeof(slider_t),
    .create = lv_obj_create,
};

/* --- Styles --- */

/* The knob and the track can be smaller than a finger. The widget itself has the size of the target. LV_PART_ITEMS is the
 * track, and LV_PART_INDICATOR is its filled part. The header names the parts, because an app can change their styles. */

static const emp_style_t base_style = {.name = "slider", .w = 40, .min_w = EMP_TARGET_MIN, .min_h = EMP_TARGET_MIN};

static const emp_style_t track_style = {
    .name = "slider track",
    .radius = EMP_RADIUS_FULL, .transition = EMP_TRANSITION_COLORS, .bg = EMP_SECONDARY, .bg.mix = 10,
    .disabled = {.bg = EMP_SECONDARY},
};

static const emp_style_t fill_style = {
    .name = "slider fill",
    .radius = EMP_RADIUS_FULL, .transition = EMP_TRANSITION_COLORS, .bg = EMP_PRIMARY,
    .hover = {.bg = EMP_PRIMARY, .bg.mix = 15},
    .pressed = {.bg = EMP_PRIMARY, .bg.mix = 30},
    .disabled = {.bg = EMP_PRIMARY, .bg.opacity = 50},
};

/* Hover adds a halo, and pressed fills the knob. A thin line that only changes its color is not easy to see. The focus
 * ring replaces the halo. */
static const emp_style_t knob_style = {
    .name = "slider knob",
    .radius = EMP_RADIUS_FULL, .transition = EMP_TRANSITION_COLORS,
    .bg = EMP_BACKGROUND, .border = 2, .border_color = EMP_PRIMARY,
    .hover = {.border_color = EMP_PRIMARY, .border_color.mix = 15,
              .outline = 4, .outline_color = EMP_PRIMARY, .outline_color.opacity = 25},
    .pressed = {.bg = EMP_PRIMARY, .bg.mix = 30, .border_color = EMP_PRIMARY, .border_color.mix = 30},
    .disabled = {.bg = EMP_BACKGROUND, .border_color = EMP_PRIMARY, .border_color.opacity = 50,
                 .outline_color = EMP_TRANSPARENT},
};

static const emp_style_t size_styles[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "slider small", .h = 6},
    [EMP_SIZE_MD] = {.name = "slider medium", .h = 6},
    [EMP_SIZE_LG] = {.name = "slider large", .h = 7},
};

static const emp_style_t track_sizes[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "slider track small", .h = 1},
    [EMP_SIZE_MD] = {.name = "slider track medium", .h = 1.5f},
    [EMP_SIZE_LG] = {.name = "slider track large", .h = 2},
};

static const emp_style_t knob_sizes[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "slider knob small", .w = 3, .h = 3},
    [EMP_SIZE_MD] = {.name = "slider knob medium", .w = 4, .h = 4},
    [EMP_SIZE_LG] = {.name = "slider knob large", .w = 5, .h = 5},
};

typedef struct part_style {
    lv_part_t part;
    const emp_style_t *style;
} part_style_t;

/* The ring is on the knob, thus this function replaces emp_component_set_styles. */
static emp_result_t set_styles(lv_obj_t *widget, const emp_slider_desc_t *desc)
{
    const part_style_t styles[] = {
        {LV_PART_MAIN, &base_style},
        {LV_PART_MAIN, &size_styles[desc->size]},
        {LV_PART_ITEMS, &track_style},
        {LV_PART_ITEMS, &track_sizes[desc->size]},
        {LV_PART_INDICATOR, &fill_style},
        {LV_PART_INDICATOR, &track_sizes[desc->size]},
        {LV_PART_KNOB, &emp_focus_ring},
        {LV_PART_KNOB, &knob_style},
        {LV_PART_KNOB, &knob_sizes[desc->size]},
    };
    emp_result_t result = EMP_OK;
    for (size_t i = 0; i < sizeof(styles) / sizeof(styles[0]) && result == EMP_OK; i++) {
        result = emp_style_apply_part(widget, styles[i].part, styles[i].style);
    }
    return result == EMP_OK && desc->style != NULL ? emp_style_apply(widget, desc->style) : result;
}

/* --- Geometry --- */

/* The knob stays inside of the widget, thus its center moves on a shorter line than the track. */
typedef struct knob_line {
    int32_t knob;   /* the width of the knob */
    int32_t start;  /* the center of the knob at the first step */
    int32_t length; /* the distance to its center at the last step. It can be 0 or negative in a very small widget. */
} knob_line_t;

static knob_line_t find_line(const lv_obj_t *widget)
{
    lv_area_t area;
    lv_obj_get_coords(widget, &area);
    const int32_t knob = lv_obj_get_style_width(widget, LV_PART_KNOB);
    return (knob_line_t){.knob = knob, .start = area.x1 + knob / 2, .length = lv_area_get_width(&area) - knob};
}

/* Draws one part in the vertical center of the widget. */
static void draw_part(lv_obj_t *widget, lv_layer_t *layer, lv_part_t part, int32_t x, int32_t width)
{
    lv_area_t area;
    lv_obj_get_coords(widget, &area);
    const int32_t height = lv_obj_get_style_height(widget, part);
    area.x1 = x;
    area.x2 = x + width - 1;
    area.y1 += (lv_area_get_height(&area) - height) / 2;
    area.y2 = area.y1 + height - 1;
    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.base.layer = layer;
    lv_obj_init_draw_rect_dsc(widget, part, &rect);
    lv_draw_rect(layer, &rect, &area);
}

static void draw(lv_event_t *event)
{
    lv_obj_t *widget = lv_event_get_current_target_obj(event);
    const slider_t *slider = lv_event_get_user_data(event);
    lv_layer_t *layer = lv_event_get_layer(event);
    const knob_line_t line = find_line(widget);
    const double length = LV_MAX(line.length, 0);
    const int32_t center = line.start + (int32_t)lround(slider->index / slider->range.count * length);
    const int32_t left = line.start - line.knob / 2;
    draw_part(widget, layer, LV_PART_ITEMS, left, lv_obj_get_width(widget));
    draw_part(widget, layer, LV_PART_INDICATOR, left, center - left);
    draw_part(widget, layer, LV_PART_KNOB, center - line.knob / 2, line.knob);
}

/* The halo and the focus ring are outside of the knob, and at the ends also outside of the widget. */
static void find_draw_size(lv_event_t *event)
{
    const int32_t size = lv_obj_calculate_ext_draw_size(lv_event_get_current_target_obj(event), LV_PART_KNOB);
    lv_event_set_ext_draw_size(event, size);
}

/* LVGL returns an error for a widget that is not visible. It then has nothing to draw. */
static void redraw(const lv_obj_t *widget)
{
    (void)lv_obj_invalidate(widget);
}

/* --- Callbacks of the app --- */

static void change(lv_obj_t *widget, slider_t *slider, double index)
{
    if (fabs(index - slider->index) < 0.5) {
        return;
    }
    slider->index = index;
    slider->uncommitted = true;
    redraw(widget);
    if (slider->on_change != NULL) {
        /* The app can delete the slider here, thus this is the last step. */
        slider->on_change(widget, emp_slider_range_value(&slider->range, index), slider->component.user_data);
    }
}

/* It is a separate callback of LVGL after the callback that changes the value. LVGL does not call it if on_change deleted
 * the slider. */
static void commit(lv_event_t *event)
{
    slider_t *slider = lv_event_get_user_data(event);
    if (!slider->uncommitted) {
        return;
    }
    slider->uncommitted = false;
    if (slider->on_commit != NULL) {
        /* The app can delete the slider here, thus this is the last step. */
        slider->on_commit(lv_event_get_current_target_obj(event),
                          emp_slider_range_value(&slider->range, slider->index), slider->component.user_data);
    }
}

/* --- Input --- */

/* Handles the press, the moves and the release. Enter also sends a press, but it does not change the value. */
static void drag(lv_event_t *event)
{
    const lv_indev_t *device = lv_event_get_indev(event);
    if (device == NULL || lv_indev_get_type(device) != LV_INDEV_TYPE_POINTER) {
        return;
    }
    lv_obj_t *widget = lv_event_get_current_target_obj(event);
    slider_t *slider = lv_event_get_user_data(event);
    lv_point_t point;
    lv_indev_get_point(device, &point);
    lv_obj_transform_point(widget, &point, LV_OBJ_POINT_TRANSFORM_FLAG_INVERSE_RECURSIVE);
    const bool is_new = lv_event_get_code(event) == LV_EVENT_PRESSED;
    if (!is_new && point.x == slider->last_x) {
        return; /* LVGL also sends the event for a mouse that does not move. The app can set a different value then. */
    }
    slider->last_x = point.x;
    const knob_line_t line = find_line(widget);
    if (line.length > 0) {
        const double part = ((double)point.x - line.start) / line.length;
        change(widget, slider, round(fmax(0.0, fmin(part, 1.0)) * slider->range.count));
    }
}

/* A held key repeats, and each repeat moves the slider. */
static void press_key(lv_event_t *event)
{
    slider_t *slider = lv_event_get_user_data(event);
    const double page = fmax(1.0, floor(slider->range.count / 10.0));
    double index = slider->index;
    switch (lv_event_get_key(event)) {
    case LV_KEY_RIGHT:
    case LV_KEY_UP:
        index += 1.0;
        break;
    case LV_KEY_LEFT:
    case LV_KEY_DOWN:
        index -= 1.0;
        break;
    case EMP_KEY_PAGE_UP:
        index += page;
        break;
    case EMP_KEY_PAGE_DOWN:
        index -= page;
        break;
    case LV_KEY_HOME:
        index = 0.0;
        break;
    case LV_KEY_END:
        index = slider->range.count;
        break;
    default:
        break;
    }
    change(lv_event_get_current_target_obj(event), slider, fmax(0.0, fmin(index, slider->range.count)));
}

typedef struct handler {
    lv_event_cb_t callback;
    lv_event_code_t code;
} handler_t;

static emp_result_t add_handlers(lv_obj_t *widget, slider_t *slider)
{
    /* For one event, LVGL calls the callbacks in this order. */
    static const handler_t handlers[] = {
        {draw, LV_EVENT_DRAW_MAIN},       {find_draw_size, LV_EVENT_REFR_EXT_DRAW_SIZE},
        {drag, LV_EVENT_PRESSED},         {drag, LV_EVENT_PRESSING},
        {drag, LV_EVENT_RELEASED},        {press_key, LV_EVENT_KEY},
        {commit, LV_EVENT_RELEASED},      {commit, LV_EVENT_PRESS_LOST},
        {commit, LV_EVENT_KEY},
    };
    for (size_t i = 0; i < sizeof(handlers) / sizeof(handlers[0]); i++) {
        if (lv_obj_add_event_cb(widget, handlers[i].callback, handlers[i].code, slider) == NULL) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
    }
    lv_obj_refresh_ext_draw_size(widget);
    return EMP_OK;
}

/* --- Create --- */

static emp_result_t check_value(const emp_slider_range_t *range, double value)
{
    if (value >= range->min && value <= range->max) {
        return EMP_OK;
    }
    emp_log(EMP_LOG_ERROR, "The value %g of a slider is not in its range from %g to %g.", value, range->min, range->max);
    return EMP_ERROR_INVALID_ARGUMENT;
}

/* Replaces the values 0 of the descriptor with their defaults. */
static void use_defaults(emp_slider_desc_t *desc)
{
    if (fpclassify(desc->min) == FP_ZERO && fpclassify(desc->max) == FP_ZERO) {
        desc->max = 100.0;
    }
    if (fpclassify(desc->step) == FP_ZERO) {
        desc->step = 1.0;
    }
    if (fpclassify(desc->value) == FP_ZERO && (desc->min > 0.0 || desc->max < 0.0)) {
        desc->value = desc->min;
    }
}

static emp_result_t check(const lv_obj_t *parent, const emp_slider_desc_t *desc, emp_slider_range_t *range)
{
    emp_result_t result = emp_component_check(&slider_type, parent);
    if (result == EMP_OK) {
        result = emp_component_check_enum(&slider_type, "size", (uint32_t)desc->size, EMP_SIZE_COUNT);
    }
    if (result != EMP_OK) {
        return result;
    }
    const char *reason = emp_slider_range_start(range, desc->min, desc->max, desc->step);
    if (reason != NULL) {
        emp_log(EMP_LOG_ERROR, "A slider cannot use min %g, max %g and step %g: %s.", desc->min, desc->max, desc->step,
                reason);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return check_value(range, desc->value);
}

static emp_result_t set_up(lv_obj_t *widget, const emp_slider_desc_t *desc, const emp_slider_range_t *range)
{
    slider_t *slider = emp_component_data(widget, &slider_type);
    slider->range = *range;
    slider->index = emp_slider_range_index(range, desc->value);
    slider->on_change = desc->on_change;
    slider->on_commit = desc->on_commit;
    /* A drag moves the slider and not a parent that scrolls. The mouse wheel still scrolls the parent. */
    lv_obj_set_scroll_chain_hor(widget, false);
    lv_obj_set_scroll_chain_ver(widget, false);
    const emp_result_t result = set_styles(widget, desc);
    return result == EMP_OK ? add_handlers(widget, slider) : result;
}

lv_obj_t *emp_slider_create(lv_obj_t *parent, const emp_slider_desc_t *desc)
{
    emp_slider_desc_t used = desc != NULL ? *desc : (emp_slider_desc_t){0};
    use_defaults(&used);
    emp_slider_range_t range = {0};
    const emp_result_t result = check(parent, &used, &range);
    if (result != EMP_OK) {
        return emp_component_fail(result);
    }
    lv_obj_t *widget = emp_component_create(&slider_type, parent);
    if (widget == NULL) {
        return NULL;
    }
    const emp_component_desc_t common = {
        .accessible_name = used.accessible_name,
        .user_data = used.user_data,
        .disabled = used.disabled,
    };
    return emp_component_finish(widget, &common, set_up(widget, &used, &range));
}

/* --- Change --- */

emp_result_t emp_slider_set_value(lv_obj_t *slider, double value)
{
    slider_t *data = emp_component_data(slider, &slider_type);
    if (data == NULL) {
        return emp_component_data_error();
    }
    const emp_result_t result = check_value(&data->range, value);
    if (result != EMP_OK) {
        return result;
    }
    const double index = emp_slider_range_index(&data->range, value);
    if (fabs(index - data->index) >= 0.5) {
        data->index = index;
        redraw(slider);
    }
    return EMP_OK;
}

double emp_slider_value(const lv_obj_t *slider)
{
    const slider_t *data = emp_component_data(slider, &slider_type);
    return data != NULL ? emp_slider_range_value(&data->range, data->index) : 0.0;
}
