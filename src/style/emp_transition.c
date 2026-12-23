/* Transitions between the states of a widget.
 *
 * LVGL has style transitions, but they are not sufficient. docs/modules.md gives the reasons.
 *
 * During a transition, a widget has one more LVGL style with the values of this moment: the overlay. Its selector has
 * all states of the widget, thus it is stronger than the styles of the sheet. After the transition, the widget loses
 * the overlay, and the values of the sheet apply again. */

#include "style_private.h"

#include <emp_internal/memory.h>
#include <emp_internal/system.h>

#include <math.h>
#include <string.h>

/* Milliseconds between two changes of the values, if the monitor is not known. A frame of the testkit has this time. */
enum { DEFAULT_PERIOD = 10 };

/* --- The properties that can change smoothly --- */

typedef enum property_id {
    BG_COLOR, BG_OPA, BG_MAIN_OPA, BG_GRAD_COLOR, BG_GRAD_OPA, BG_GRAD_DIR,
    BORDER_COLOR, BORDER_OPA, BORDER_WIDTH,
    OUTLINE_COLOR, OUTLINE_OPA, OUTLINE_WIDTH, OUTLINE_PAD,
    SHADOW_COLOR, SHADOW_OPA, SHADOW_WIDTH, SHADOW_OFFSET_X, SHADOW_OFFSET_Y, SHADOW_SPREAD,
    TEXT_COLOR, TEXT_OPA,
    OPACITY, OPACITY_LAYERED,
    RADIUS,
    PAD_TOP, PAD_BOTTOM, PAD_LEFT, PAD_RIGHT, PAD_ROW, PAD_COLUMN,
    MARGIN_TOP, MARGIN_BOTTOM, MARGIN_LEFT, MARGIN_RIGHT,
    WIDTH, HEIGHT, MIN_WIDTH, MIN_HEIGHT, MAX_WIDTH, MAX_HEIGHT,
    POSITION_X, POSITION_Y, TRANSLATE_X, TRANSLATE_Y,
    PROPERTY_COUNT
} property_id_t;

typedef enum property_kind {
    KIND_COLOR,
    KIND_NUMBER,
    KIND_LENGTH,  /* display pixels, a percentage or LV_SIZE_CONTENT */
    KIND_RADIUS,  /* display pixels or LV_RADIUS_CIRCLE */
    KIND_KEYWORD  /* It has no values between two values. */
} property_kind_t;

typedef struct property {
    lv_style_prop_t name;
    property_kind_t kind;
    emp_transition_t transition; /* the transition that contains it. EMP_TRANSITION_ALL contains all properties. */
} property_t;

static const property_t properties[PROPERTY_COUNT] = {
    [BG_COLOR] = {LV_STYLE_BG_COLOR, KIND_COLOR, EMP_TRANSITION_COLORS},
    [BG_OPA] = {LV_STYLE_BG_OPA, KIND_NUMBER, EMP_TRANSITION_COLORS},
    [BG_MAIN_OPA] = {LV_STYLE_BG_MAIN_OPA, KIND_NUMBER, EMP_TRANSITION_COLORS},
    [BG_GRAD_COLOR] = {LV_STYLE_BG_GRAD_COLOR, KIND_COLOR, EMP_TRANSITION_COLORS},
    [BG_GRAD_OPA] = {LV_STYLE_BG_GRAD_OPA, KIND_NUMBER, EMP_TRANSITION_COLORS},
    [BG_GRAD_DIR] = {LV_STYLE_BG_GRAD_DIR, KIND_KEYWORD, EMP_TRANSITION_COLORS},
    [BORDER_COLOR] = {LV_STYLE_BORDER_COLOR, KIND_COLOR, EMP_TRANSITION_COLORS},
    [BORDER_OPA] = {LV_STYLE_BORDER_OPA, KIND_NUMBER, EMP_TRANSITION_COLORS},
    [BORDER_WIDTH] = {LV_STYLE_BORDER_WIDTH, KIND_NUMBER, EMP_TRANSITION_ALL},
    [OUTLINE_COLOR] = {LV_STYLE_OUTLINE_COLOR, KIND_COLOR, EMP_TRANSITION_COLORS},
    [OUTLINE_OPA] = {LV_STYLE_OUTLINE_OPA, KIND_NUMBER, EMP_TRANSITION_COLORS},
    [OUTLINE_WIDTH] = {LV_STYLE_OUTLINE_WIDTH, KIND_NUMBER, EMP_TRANSITION_ALL},
    [OUTLINE_PAD] = {LV_STYLE_OUTLINE_PAD, KIND_NUMBER, EMP_TRANSITION_ALL},
    [SHADOW_COLOR] = {LV_STYLE_SHADOW_COLOR, KIND_COLOR, EMP_TRANSITION_ALL},
    [SHADOW_OPA] = {LV_STYLE_SHADOW_OPA, KIND_NUMBER, EMP_TRANSITION_ALL},
    [SHADOW_WIDTH] = {LV_STYLE_SHADOW_WIDTH, KIND_NUMBER, EMP_TRANSITION_ALL},
    [SHADOW_OFFSET_X] = {LV_STYLE_SHADOW_OFFSET_X, KIND_NUMBER, EMP_TRANSITION_ALL},
    [SHADOW_OFFSET_Y] = {LV_STYLE_SHADOW_OFFSET_Y, KIND_NUMBER, EMP_TRANSITION_ALL},
    [SHADOW_SPREAD] = {LV_STYLE_SHADOW_SPREAD, KIND_NUMBER, EMP_TRANSITION_ALL},
    [TEXT_COLOR] = {LV_STYLE_TEXT_COLOR, KIND_COLOR, EMP_TRANSITION_COLORS},
    [TEXT_OPA] = {LV_STYLE_TEXT_OPA, KIND_NUMBER, EMP_TRANSITION_COLORS},
    [OPACITY] = {LV_STYLE_OPA, KIND_NUMBER, EMP_TRANSITION_OPACITY},
    [OPACITY_LAYERED] = {LV_STYLE_OPA_LAYERED, KIND_NUMBER, EMP_TRANSITION_OPACITY},
    [RADIUS] = {LV_STYLE_RADIUS, KIND_RADIUS, EMP_TRANSITION_ALL},
    [PAD_TOP] = {LV_STYLE_PAD_TOP, KIND_NUMBER, EMP_TRANSITION_ALL},
    [PAD_BOTTOM] = {LV_STYLE_PAD_BOTTOM, KIND_NUMBER, EMP_TRANSITION_ALL},
    [PAD_LEFT] = {LV_STYLE_PAD_LEFT, KIND_NUMBER, EMP_TRANSITION_ALL},
    [PAD_RIGHT] = {LV_STYLE_PAD_RIGHT, KIND_NUMBER, EMP_TRANSITION_ALL},
    [PAD_ROW] = {LV_STYLE_PAD_ROW, KIND_NUMBER, EMP_TRANSITION_ALL},
    [PAD_COLUMN] = {LV_STYLE_PAD_COLUMN, KIND_NUMBER, EMP_TRANSITION_ALL},
    [MARGIN_TOP] = {LV_STYLE_MARGIN_TOP, KIND_NUMBER, EMP_TRANSITION_ALL},
    [MARGIN_BOTTOM] = {LV_STYLE_MARGIN_BOTTOM, KIND_NUMBER, EMP_TRANSITION_ALL},
    [MARGIN_LEFT] = {LV_STYLE_MARGIN_LEFT, KIND_NUMBER, EMP_TRANSITION_ALL},
    [MARGIN_RIGHT] = {LV_STYLE_MARGIN_RIGHT, KIND_NUMBER, EMP_TRANSITION_ALL},
    [WIDTH] = {LV_STYLE_WIDTH, KIND_LENGTH, EMP_TRANSITION_ALL},
    [HEIGHT] = {LV_STYLE_HEIGHT, KIND_LENGTH, EMP_TRANSITION_ALL},
    [MIN_WIDTH] = {LV_STYLE_MIN_WIDTH, KIND_LENGTH, EMP_TRANSITION_ALL},
    [MIN_HEIGHT] = {LV_STYLE_MIN_HEIGHT, KIND_LENGTH, EMP_TRANSITION_ALL},
    [MAX_WIDTH] = {LV_STYLE_MAX_WIDTH, KIND_LENGTH, EMP_TRANSITION_ALL},
    [MAX_HEIGHT] = {LV_STYLE_MAX_HEIGHT, KIND_LENGTH, EMP_TRANSITION_ALL},
    [POSITION_X] = {LV_STYLE_X, KIND_LENGTH, EMP_TRANSITION_ALL},
    [POSITION_Y] = {LV_STYLE_Y, KIND_LENGTH, EMP_TRANSITION_ALL},
    [TRANSLATE_X] = {LV_STYLE_TRANSLATE_X, KIND_LENGTH, EMP_TRANSITION_ALL},
    [TRANSLATE_Y] = {LV_STYLE_TRANSLATE_Y, KIND_LENGTH, EMP_TRANSITION_ALL},
};

/* A color and the values that can make it invisible */
static const struct {
    property_id_t color;
    property_id_t opacity;
    property_id_t width; /* PROPERTY_COUNT: the layer has no width. */
} layers[] = {
    {BG_COLOR, BG_OPA, PROPERTY_COUNT},
    {BORDER_COLOR, BORDER_OPA, BORDER_WIDTH},
    {OUTLINE_COLOR, OUTLINE_OPA, OUTLINE_WIDTH},
    {SHADOW_COLOR, SHADOW_OPA, SHADOW_WIDTH},
    {TEXT_COLOR, TEXT_OPA, PROPERTY_COUNT},
};

/* --- Values --- */

typedef struct values {
    lv_style_value_t of[PROPERTY_COUNT];
} values_t;

static bool is_horizontal(property_id_t id)
{
    return id == WIDTH || id == MIN_WIDTH || id == MAX_WIDTH || id == POSITION_X || id == TRANSLATE_X;
}

static bool are_equal(property_id_t id, lv_style_value_t first, lv_style_value_t second)
{
    return properties[id].kind == KIND_COLOR ? lv_color_eq(first.color, second.color) : first.num == second.num;
}

/* A percentage of a parent that is as large as its content has no fixed value. */
static bool has_pixels(const lv_obj_t *widget, lv_part_t part, property_id_t id, lv_style_value_t length)
{
    if (!LV_COORD_IS_PCT(length.num)) {
        /* LV_COORD_MAX is the default of the largest size: no limit. */
        return LV_COORD_IS_PX(length.num) && length.num != LV_COORD_MAX;
    }
    if (id == TRANSLATE_X || id == TRANSLATE_Y) {
        return part == LV_PART_MAIN;
    }
    const lv_obj_t *parent = lv_obj_get_parent(widget);
    const lv_style_prop_t side = is_horizontal(id) ? LV_STYLE_WIDTH : LV_STYLE_HEIGHT;
    return part == LV_PART_MAIN && parent != NULL &&
           lv_obj_get_style_prop(parent, LV_PART_MAIN, side).num != LV_SIZE_CONTENT;
}

static bool can_mix(const lv_obj_t *widget, lv_part_t part, property_id_t id, lv_style_value_t from,
                    lv_style_value_t to)
{
    if (properties[id].kind == KIND_LENGTH) {
        return has_pixels(widget, part, id, from) && has_pixels(widget, part, id, to);
    }
    return properties[id].kind != KIND_KEYWORD;
}

static int32_t mix_numbers(int32_t from, int32_t to, float part)
{
    return from + (int32_t)lroundf((float)(to - from) * part);
}

/* Changes a percentage into display pixels, as LVGL does it. */
static int32_t pixels_of(const lv_obj_t *widget, property_id_t id, int32_t length)
{
    if (!LV_COORD_IS_PCT(length)) {
        return length;
    }
    const int32_t percent = LV_COORD_GET_PCT(length);
    if (id == TRANSLATE_X || id == TRANSLATE_Y) {
        return percent * (id == TRANSLATE_X ? lv_obj_get_width(widget) : lv_obj_get_height(widget)) / 100;
    }
    const lv_obj_t *parent = lv_obj_get_parent(widget);
    const int32_t whole = is_horizontal(id) ? lv_obj_get_content_width(parent) : lv_obj_get_content_height(parent);
    int32_t margin = 0; /* It is a part of a size in percent. */
    if (id == WIDTH) {
        margin = lv_obj_get_style_margin_left(widget, LV_PART_MAIN) + lv_obj_get_style_margin_right(widget, LV_PART_MAIN);
    } else if (id == HEIGHT) {
        margin = lv_obj_get_style_margin_top(widget, LV_PART_MAIN) + lv_obj_get_style_margin_bottom(widget, LV_PART_MAIN);
    }
    return percent * whole / 100 - margin;
}

/* LV_RADIUS_CIRCLE is a very large number. The largest visible radius is one half of the shorter side. */
static int32_t visible_radius(const lv_obj_t *widget, int32_t radius)
{
    return radius != LV_RADIUS_CIRCLE ? radius
                                      : LV_MIN(lv_obj_get_width(widget), lv_obj_get_height(widget)) / 2 + 1;
}

/* Calculates in display pixels, also for percentages: LVGL has only whole percents, and these steps are visible. The
 * size of the parent can change during a transition, thus each call reads it. */
static lv_style_value_t mix(const lv_obj_t *widget, property_id_t id, lv_style_value_t from, lv_style_value_t to,
                            float part)
{
    switch (properties[id].kind) {
    case KIND_COLOR:
        return (lv_style_value_t){.color = lv_color_make((uint8_t)mix_numbers(from.color.red, to.color.red, part),
                                                         (uint8_t)mix_numbers(from.color.green, to.color.green, part),
                                                         (uint8_t)mix_numbers(from.color.blue, to.color.blue, part))};
    case KIND_LENGTH:
        return (lv_style_value_t){.num = mix_numbers(pixels_of(widget, id, from.num), pixels_of(widget, id, to.num),
                                                     part)};
    case KIND_RADIUS:
        return (lv_style_value_t){.num = mix_numbers(visible_radius(widget, from.num), visible_radius(widget, to.num),
                                                     part)};
    default:
        return (lv_style_value_t){.num = mix_numbers(from.num, to.num, part)};
    }
}

/* Reads the values of the widget as if it also had these states. */
static void read_values(const lv_obj_t *widget, lv_part_t part, lv_state_t more_states, values_t *values)
{
    const lv_part_t part_and_states = (lv_part_t)((unsigned int)part | (unsigned int)more_states);
    for (size_t i = 0; i < PROPERTY_COUNT; i++) {
        values->of[i] = lv_obj_get_style_prop(widget, part_and_states, properties[i].name);
    }
}

/* Enables or disables the blocks of the sheet that did not apply to the old states. */
static void enable_new_blocks(lv_obj_t *widget, lv_part_t part, const emp_sheet_t *sheet, lv_state_t old_state,
                              bool enabled)
{
    const unsigned int new_state = (unsigned int)lv_obj_get_state(widget);
    for (size_t i = 0; i < sheet->block_count; i++) {
        const unsigned int states = (unsigned int)sheet->blocks[i].states;
        if ((states & ~(unsigned int)old_state) != 0U && (states & ~(new_state | (unsigned int)old_state)) == 0U) {
            lv_obj_set_style_enabled(widget, &sheet->blocks[i].style, (lv_style_selector_t)part | states, enabled);
        }
    }
}

/* Reads the values of the state before. They can also come from the LVGL theme, from the app or from a parent, thus the
 * sheet is not sufficient. LVGL can only read more states than the widget has, not fewer states. */
static void read_old_values(lv_obj_t *widget, lv_part_t part, const emp_sheet_t *sheet, lv_state_t old_state,
                            values_t *values)
{
    enable_new_blocks(widget, part, sheet, old_state, false);
    read_values(widget, part, old_state, values);
    enable_new_blocks(widget, part, sheet, old_state, true);
}

static bool is_layer_visible(size_t layer, const values_t *values)
{
    return values->of[layers[layer].opacity].num > 0 &&
           (layers[layer].width == PROPERTY_COUNT || values->of[layers[layer].width].num > 0);
}

/* A layer that is invisible at one end gets the color of the other end and the opacity 0. Otherwise a background that
 * appears would start with white, and a shadow that appears would be too dark. */
static void complete_layers(values_t *from, values_t *to)
{
    for (size_t i = 0; i < sizeof(layers) / sizeof(layers[0]); i++) {
        const bool was_visible = is_layer_visible(i, from);
        const bool gets_visible = is_layer_visible(i, to);
        if (was_visible && gets_visible) {
            continue;
        }
        values_t *hidden = was_visible ? to : from;
        const values_t *other = was_visible ? from : to;
        hidden->of[layers[i].color] = other->of[layers[i].color];
        hidden->of[layers[i].opacity].num = gets_visible || was_visible ? 0 : other->of[layers[i].opacity].num;
    }
}

/* A gradient does not change smoothly into a plain background or into a different direction. */
static void skip_gradient_change(values_t *from, const values_t *to)
{
    if (from->of[BG_GRAD_DIR].num != to->of[BG_GRAD_DIR].num) {
        for (size_t i = BG_COLOR; i <= BG_GRAD_DIR; i++) {
            from->of[i] = to->of[i];
        }
    }
}

/* --- Runs --- */

/* The change of one property */
typedef struct track {
    bool active;
    emp_ease_t ease;
    uint32_t start; /* the time of the clock */
    uint32_t delay;
    uint32_t duration;
    lv_style_value_t from;
    lv_style_value_t to;
    lv_style_value_t now;
} track_t;

/* The transition of one part of a widget. The list keeps the runs for later transitions, thus a transition usually
 * needs no new memory in Empennage. */
typedef struct run {
    struct run *next;
    lv_obj_t *widget; /* NULL: this run is free. */
    lv_part_t part;
    lv_style_selector_t selector; /* of the overlay */
    lv_style_t overlay;
    track_t tracks[PROPERTY_COUNT];
} run_t;

static run_t *first_run;
static size_t active_count;
static lv_timer_t *timer; /* It is paused if no transition runs. */
static uint32_t timer_period;

static run_t *find_run(const lv_obj_t *widget, lv_part_t part)
{
    if (active_count == 0U) {
        return NULL;
    }
    run_t *run = first_run;
    while (run != NULL && (run->widget != widget || run->part != part)) {
        run = run->next;
    }
    return run;
}

/* The monitor of the fastest window can change during a transition. */
static void update_period(void)
{
    const uint32_t frame_period = emp_system_frame_period();
    const uint32_t period = frame_period != 0U ? frame_period : (uint32_t)DEFAULT_PERIOD;
    if (period != timer_period) {
        timer_period = period;
        lv_timer_set_period(timer, period);
    }
}

/* Returns NULL if there is no memory. */
static run_t *start_run(lv_obj_t *widget, lv_part_t part)
{
    run_t *run = first_run;
    while (run != NULL && run->widget != NULL) {
        run = run->next;
    }
    if (run == NULL) {
        run = emp_alloc_zeroed(1, sizeof(*run));
        if (run == NULL) {
            return NULL;
        }
        lv_style_init(&run->overlay);
        run->next = first_run;
        first_run = run;
    }
    run->widget = widget;
    run->part = part;
    (void)memset(run->tracks, 0, sizeof(run->tracks));
    if (active_count == 0U) {
        update_period();
        lv_timer_reset(timer);
        lv_timer_resume(timer);
    }
    active_count++;
    return run;
}

static void end_run(run_t *run)
{
    run->widget = NULL;
    active_count--;
    if (active_count == 0U) {
        lv_timer_pause(timer);
    }
}

/* Adds or removes the overlay. LVGL then calculates nothing: refresh does this for the properties that change. */
static void add_overlay(run_t *run)
{
    run->selector = (lv_style_selector_t)run->part | (lv_style_selector_t)lv_obj_get_state(run->widget);
    lv_obj_enable_style_refresh(false);
    lv_obj_add_style(run->widget, &run->overlay, run->selector);
    lv_obj_enable_style_refresh(true);
}

static void remove_overlay(const run_t *run)
{
    lv_obj_enable_style_refresh(false);
    lv_obj_remove_style(run->widget, &run->overlay, run->selector);
    lv_obj_enable_style_refresh(true);
}

/* Draws the widget again. The size and the layout are calculated only if a changed property needs it, and one time. */
static void refresh(lv_obj_t *widget, lv_part_t part, const bool changed[PROPERTY_COUNT])
{
    static const uint8_t flags[] = {LV_STYLE_PROP_FLAG_LAYOUT_UPDATE, LV_STYLE_PROP_FLAG_EXT_DRAW_UPDATE,
                                    LV_STYLE_PROP_FLAG_LAYER_UPDATE};
    unsigned int done = 0;
    bool is_drawn = false;
    for (size_t i = 0; i < PROPERTY_COUNT; i++) {
        unsigned int needed = 0;
        for (size_t k = 0; changed[i] && k < sizeof(flags); k++) {
            needed |= lv_style_prop_has_flag(properties[i].name, flags[k]) ? (unsigned int)flags[k] : 0U;
        }
        if (changed[i] && (!is_drawn || (needed & ~done) != 0U)) {
            lv_obj_refresh_style(widget, part, properties[i].name);
            is_drawn = true;
            done |= needed;
        }
    }
}

/* --- Start of a transition --- */

/* Starts, keeps or ends the track of each property. Returns false if no track is active. */
static bool make_tracks(run_t *run, const emp_block_motion_t *motion, const values_t *from, const values_t *to,
                        const values_t *final)
{
    bool has_track = false;
    for (size_t i = 0; i < PROPERTY_COUNT; i++) {
        const property_id_t id = (property_id_t)i;
        track_t *track = &run->tracks[i];
        const bool is_selected =
            motion->transition == EMP_TRANSITION_ALL || motion->transition == properties[i].transition;
        if (!is_selected || are_equal(id, from->of[i], final->of[i]) ||
            !can_mix(run->widget, run->part, id, from->of[i], to->of[i])) {
            track->active = false;
            continue;
        }
        has_track = true;
        if (track->active && are_equal(id, track->to, to->of[i])) {
            continue; /* The new state has no effect on this property. */
        }
        *track = (track_t){.active = true, .ease = motion->ease, .start = lv_tick_get(), .delay = motion->delay,
                           .duration = motion->duration, .from = from->of[i], .to = to->of[i], .now = from->of[i]};
    }
    return has_track;
}

/* Gives the widget an overlay with the values of this moment. */
static void write_overlay(run_t *run)
{
    lv_style_reset(&run->overlay);
    for (size_t i = 0; i < PROPERTY_COUNT; i++) {
        if (run->tracks[i].active) {
            lv_style_set_prop(&run->overlay, properties[i].name, run->tracks[i].now);
        }
    }
    add_overlay(run);
}

static const emp_sheet_block_t *find_block(const emp_sheet_t *sheet, lv_state_t state)
{
    const emp_sheet_block_t *result = &sheet->blocks[0]; /* the block without states */
    for (size_t i = 1; i < sheet->block_count; i++) {
        const emp_sheet_block_t *block = &sheet->blocks[i];
        if (((unsigned int)block->states & ~(unsigned int)state) == 0U && block->states > result->states) {
            result = block;
        }
    }
    return result;
}

void emp_transition_change_state(lv_obj_t *widget, lv_part_t part, const emp_sheet_t *sheet, lv_state_t old_state)
{
    run_t *run = find_run(widget, part);
    const emp_sheet_block_t *block = find_block(sheet, lv_obj_get_state(widget));
    const bool can_run = block->motion.transition != EMP_TRANSITION_NONE && !emp_motion_is_reduced();
    if (run == NULL && (!can_run || block == find_block(sheet, old_state))) {
        return;
    }
    bool changed[PROPERTY_COUNT] = {false};
    if (run != NULL) {
        remove_overlay(run);
    }
    values_t final;
    values_t from;
    read_values(widget, part, LV_STATE_DEFAULT, &final);
    read_old_values(widget, part, sheet, old_state, &from);
    for (size_t i = 0; run != NULL && i < PROPERTY_COUNT; i++) {
        changed[i] = run->tracks[i].active;
        from.of[i] = changed[i] ? run->tracks[i].now : from.of[i];
    }
    run = run == NULL ? start_run(widget, part) : run;
    if (run == NULL) {
        return; /* Without memory, the change is immediate. */
    }
    values_t to = final;
    skip_gradient_change(&from, &to);
    complete_layers(&from, &to);
    const emp_block_motion_t none = {.transition = EMP_TRANSITION_NONE};
    if (make_tracks(run, can_run ? &block->motion : &none, &from, &to, &final)) {
        write_overlay(run);
    } else {
        end_run(run);
    }
    for (size_t i = 0; i < PROPERTY_COUNT; i++) {
        changed[i] = changed[i] || run->tracks[i].active;
    }
    refresh(widget, part, changed);
}

/* --- Time --- */

/* Calculates the value of this moment. Returns true at the end of the track. */
static bool move_track(const lv_obj_t *widget, property_id_t id, track_t *track)
{
    const uint32_t time = lv_tick_elaps(track->start);
    if (time >= track->delay + track->duration) {
        track->now = track->to;
        return true;
    }
    if (time > track->delay) {
        const float part = (float)(time - track->delay) / (float)track->duration;
        track->now = mix(widget, id, track->from, track->to, emp_ease(track->ease, part));
    }
    return false;
}

static void move_run(run_t *run)
{
    bool changed[PROPERTY_COUNT] = {false};
    bool is_complete = true;
    for (size_t i = 0; i < PROPERTY_COUNT; i++) {
        track_t *track = &run->tracks[i];
        if (track->active) {
            const lv_style_value_t old = track->now;
            is_complete = move_track(run->widget, (property_id_t)i, track) && is_complete;
            changed[i] = !are_equal((property_id_t)i, old, track->now);
            if (changed[i]) {
                lv_style_set_prop(&run->overlay, properties[i].name, track->now);
            }
        }
    }
    lv_obj_t *widget = run->widget;
    if (is_complete) {
        for (size_t i = 0; i < PROPERTY_COUNT; i++) {
            changed[i] = run->tracks[i].active; /* The value of the sheet can be different, for example the color of a transparent layer. */
        }
        remove_overlay(run);
        end_run(run);
    }
    refresh(widget, run->part, changed);
}

/* An app can react to a change and start or stop a transition here. The runs stay in the list, thus the loop is
 * safe. */
static void move_all(lv_timer_t *used_timer)
{
    (void)used_timer;
    update_period();
    for (run_t *run = first_run; run != NULL; run = run->next) {
        if (run->widget != NULL) {
            move_run(run);
        }
    }
}

/* --- End --- */

static void stop_run(run_t *run)
{
    lv_obj_remove_style(run->widget, &run->overlay, run->selector);
    end_run(run);
}

void emp_transition_stop(const lv_obj_t *widget, lv_part_t part)
{
    run_t *run = find_run(widget, part);
    if (run != NULL) {
        stop_run(run);
    }
}

void emp_transition_stop_all(void)
{
    for (run_t *run = first_run; run != NULL; run = run->next) {
        if (run->widget != NULL) {
            stop_run(run);
        }
    }
}

lv_style_t *emp_transition_overlay(const lv_obj_t *widget, lv_part_t part)
{
    run_t *run = find_run(widget, part);
    return run != NULL ? &run->overlay : NULL;
}

emp_result_t emp_transitions_start(void)
{
    timer_period = DEFAULT_PERIOD;
    timer = lv_timer_create(move_all, timer_period, NULL);
    if (timer == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_timer_pause(timer);
    return EMP_OK;
}

void emp_transitions_end(void)
{
    emp_transition_stop_all();
    while (first_run != NULL) {
        run_t *run = first_run;
        first_run = run->next;
        lv_style_reset(&run->overlay);
        emp_free(run);
    }
    lv_timer_delete(timer);
    timer = NULL;
}
