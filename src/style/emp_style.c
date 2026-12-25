/* Widgets and their styles: apply, remove, and update after a change of the display. */

#include "style_private.h"

#include <emp_internal/core.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <empennage/display.h>
#include <empennage/motion.h>

/* One part of a widget that has styles. The event of the widget keeps the pointer to it, because the user data of the
 * widget belongs to the app. */
typedef struct styled_part {
    lv_part_t part;
    emp_sheet_t *sheet;
    uint32_t first_frame; /* the value of frame_count when the widget got the sheet */
} styled_part_t;

/* The number of frames of all windows. It can start again at 0. */
static uint32_t frame_count;

static void delete_widget(lv_event_t *event);
static void release_part(lv_obj_t *widget, void *data);
static void change_state(lv_event_t *event);
static void change_display(lv_event_t *event);
static void count_frame(lv_event_t *event);

/* --- Parts of a widget --- */

/* Returns NULL if the callback at this index is not from this file. */
static styled_part_t *get_part_at(lv_obj_t *widget, uint32_t index)
{
    return emp_style_callback_data(widget, index, delete_widget);
}

static styled_part_t *find_part(lv_obj_t *widget, lv_part_t part)
{
    const uint32_t callback_count = emp_style_callback_count(widget);
    for (uint32_t i = 0; i < callback_count; i++) {
        styled_part_t *styled = get_part_at(widget, i);
        if (styled != NULL && styled->part == part) {
            return styled;
        }
    }
    return NULL;
}

emp_sheet_t *emp_style_sheet_of(lv_obj_t *widget, lv_part_t part)
{
    const styled_part_t *styled = find_part(widget, part);
    return styled != NULL ? styled->sheet : NULL;
}

/* Counts the frames of a display. Updates the styles of all its widgets after a change of its size or its scale. */
static emp_result_t watch_display(lv_display_t *display)
{
    const uint32_t event_count = lv_display_get_event_count(display);
    for (uint32_t i = 0; i < event_count; i++) {
        if (lv_event_dsc_get_cb(lv_display_get_event_dsc(display, i)) == change_display) {
            return EMP_OK;
        }
    }
    if (lv_display_add_event_cb(display, count_frame, LV_EVENT_RENDER_READY, NULL) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    if (lv_display_add_event_cb(display, change_display, LV_EVENT_RESOLUTION_CHANGED, NULL) == NULL) {
        (void)lv_display_remove_event_cb_with_user_data(display, count_frame, NULL);
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    return EMP_OK;
}

static styled_part_t *add_part(lv_obj_t *widget, lv_part_t part)
{
    if (watch_display(lv_obj_get_display(widget)) != EMP_OK) {
        return NULL;
    }
    styled_part_t *styled = emp_alloc_zeroed(1, sizeof(*styled));
    if (styled == NULL) {
        return NULL;
    }
    styled->part = part;
    const emp_style_callback_t for_delete = {delete_widget, LV_EVENT_DELETE, styled, release_part};
    if (emp_style_callback_add(widget, &for_delete) != EMP_OK) {
        emp_free(styled);
        return NULL;
    }
    /* This callback is after the first one. A loop that goes backward can then remove both. */
    const emp_style_callback_t for_state = {change_state, LV_EVENT_STATE_CHANGED, styled, NULL};
    if (emp_style_callback_add(widget, &for_state) != EMP_OK) {
        emp_style_callback_remove(widget, delete_widget, styled);
        emp_free(styled);
        return NULL;
    }
    return styled;
}

/* --- The LVGL styles of a widget --- */

static lv_style_selector_t selector_of(lv_part_t part, const emp_sheet_block_t *block)
{
    return (lv_style_selector_t)part | (lv_style_selector_t)block->states;
}

static void remove_sheet(lv_obj_t *widget, lv_part_t part, emp_sheet_t *sheet)
{
    for (size_t i = 0; i < sheet->block_count; i++) {
        lv_obj_remove_style(widget, &sheet->blocks[i].style, selector_of(part, &sheet->blocks[i]));
    }
}

static bool has_sheet(lv_obj_t *widget, lv_part_t part, const emp_sheet_t *sheet)
{
    for (size_t i = 0; i < sheet->block_count; i++) {
        const lv_style_selector_t selector = selector_of(part, &sheet->blocks[i]);
        if (!lv_obj_get_style_enabled(widget, &sheet->blocks[i].style, selector)) {
            return false;
        }
    }
    return true;
}

static bool have_equal_states(const emp_sheet_t *first, const emp_sheet_t *second)
{
    bool equal = first->block_count == second->block_count;
    for (size_t i = 0; i < first->block_count && equal; i++) {
        equal = first->blocks[i].states == second->blocks[i].states;
    }
    return equal;
}

/* Puts the LVGL styles of the new sheet in the place of the old ones. Thus an LVGL style that the app added later stays
 * stronger. */
static void exchange_styles(lv_obj_t *widget, lv_part_t part, emp_sheet_t *old_sheet, emp_sheet_t *new_sheet)
{
    if (old_sheet != NULL && have_equal_states(old_sheet, new_sheet) && has_sheet(widget, part, old_sheet)) {
        for (size_t i = 0; i < new_sheet->block_count; i++) {
            (void)lv_obj_replace_style(widget, &old_sheet->blocks[i].style, &new_sheet->blocks[i].style,
                                       selector_of(part, &new_sheet->blocks[i]));
        }
        return;
    }
    if (old_sheet != NULL) {
        remove_sheet(widget, part, old_sheet);
    }
    for (size_t i = 0; i < new_sheet->block_count; i++) {
        lv_obj_add_style(widget, &new_sheet->blocks[i].style, selector_of(part, &new_sheet->blocks[i]));
    }
}

/* LVGL refreshes the widget and its children for each LVGL style. A button has 16 of them, and one refresh after the last
 * one gives the same result. LVGL has one switch for all widgets, and it turns the refresh on for each new widget. Thus an
 * app cannot keep it off, and this function does not need the old value. */
static void replace_sheet(lv_obj_t *widget, lv_part_t part, emp_sheet_t *old_sheet, emp_sheet_t *new_sheet)
{
    lv_obj_enable_style_refresh(false);
    exchange_styles(widget, part, old_sheet, new_sheet);
    lv_obj_enable_style_refresh(true);
    lv_obj_refresh_style(widget, part, LV_STYLE_PROP_ANY);
}

/* --- Inherited text fields --- */

static emp_text_values_t find_inherited_text(lv_obj_t *widget, lv_part_t part)
{
    lv_obj_t *source = part == LV_PART_MAIN ? lv_obj_get_parent(widget) : widget;
    while (source != NULL) {
        const styled_part_t *styled = find_part(source, LV_PART_MAIN);
        if (styled != NULL) {
            return styled->sheet->text;
        }
        source = lv_obj_get_parent(source);
    }
    return (emp_text_values_t){0};
}

/* --- Change of the styles --- */

/* Writes the members that do not come from the app. */
static void complete_key(lv_obj_t *widget, lv_part_t part, emp_sheet_key_t *key)
{
    const lv_display_t *display = lv_obj_get_display(widget);
    key->scale = emp_display_scale(display);
    key->width_blocks = emp_style_width_blocks(display);
    key->is_main_part = part == LV_PART_MAIN;
    key->inherited = find_inherited_text(widget, part);
}

/* Selects the sheet for the key. If there is no memory, the widget does not change. */
static emp_result_t use_key(lv_obj_t *widget, styled_part_t *styled, const emp_sheet_key_t *key)
{
    emp_sheet_t *new_sheet = emp_sheet_get(key);
    if (new_sheet == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    if (styled->part == LV_PART_MAIN && (emp_layout_watch(widget, new_sheet) != EMP_OK ||
                                         emp_backdrop_watch(widget, new_sheet) != EMP_OK)) {
        emp_sheet_release(new_sheet);
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    emp_sheet_t *old_sheet = styled->sheet;
    /* An app can call lv_obj_remove_style_all. The next emp_style_apply must then add the LVGL styles again. */
    if (new_sheet != old_sheet || !has_sheet(widget, styled->part, new_sheet)) {
        emp_transition_stop(widget, styled->part);
        replace_sheet(widget, styled->part, old_sheet, new_sheet);
        styled->sheet = new_sheet;
        styled->first_frame = frame_count;
    }
    if (old_sheet != NULL) {
        emp_sheet_release(old_sheet);
    }
    return EMP_OK;
}

/* The caller refreshes the widget, or LVGL deletes it. */
static void remove_part(lv_obj_t *widget, styled_part_t *styled)
{
    /* LVGL can change the state of a widget while it deletes the widget. */
    emp_style_callback_remove(widget, change_state, styled);
    emp_transition_stop(widget, styled->part);
    if (styled->sheet != NULL) {
        lv_obj_enable_style_refresh(false);
        remove_sheet(widget, styled->part, styled->sheet);
        lv_obj_enable_style_refresh(true);
        emp_sheet_release(styled->sheet);
    }
    emp_free(styled);
}

static void release_part(lv_obj_t *widget, void *data)
{
    remove_part(widget, data);
}

static void update_part(lv_obj_t *widget, styled_part_t *styled)
{
    emp_sheet_key_t key = styled->sheet->key;
    complete_key(widget, styled->part, &key);
    if (use_key(widget, styled, &key) != EMP_OK) {
        emp_log(EMP_LOG_ERROR, "A widget keeps its old style values, because there is no memory.");
    }
}

/* LVGL calls this function for a parent before its children, thus the children see the new text fields. */
static lv_obj_tree_walk_res_t update_widget(lv_obj_t *widget, void *user_data)
{
    const lv_display_t *display = user_data;
    if (display != NULL && lv_obj_get_display(widget) != display) {
        return LV_OBJ_TREE_WALK_SKIP_CHILDREN;
    }
    styled_part_t *main_part = find_part(widget, LV_PART_MAIN);
    if (main_part != NULL) {
        update_part(widget, main_part);
    }
    const uint32_t callback_count = emp_style_callback_count(widget);
    for (uint32_t i = 0; i < callback_count; i++) {
        styled_part_t *styled = get_part_at(widget, i);
        if (styled != NULL && styled != main_part) {
            update_part(widget, styled);
        }
    }
    return LV_OBJ_TREE_WALK_NEXT;
}

static void change_display(lv_event_t *event)
{
    lv_obj_tree_walk(NULL, update_widget, lv_event_get_current_target(event));
}

static void count_frame(lv_event_t *event)
{
    (void)event;
    frame_count++;
}

/* emp_style_refresh.c describes the reason for the refresh. */
static void change_state(lv_event_t *event)
{
    lv_obj_t *widget = lv_event_get_current_target_obj(event);
    const styled_part_t *styled = lv_event_get_user_data(event);
    const lv_state_t *old_state = lv_event_get_param(event);
    const unsigned int changed = (unsigned int)*old_state ^ (unsigned int)lv_obj_get_state(widget);
    if (styled->sheet == NULL) {
        return;
    }
    if ((changed & (unsigned int)styled->sheet->refresh_states) != 0U) {
        lv_obj_refresh_style(widget, styled->part, LV_STYLE_PROP_ANY);
    }
    /* A new widget must not start with a transition, for example if the app disables it before the first frame. */
    if (styled->first_frame != frame_count) {
        emp_transition_change_state(widget, styled->part, styled->sheet, *old_state);
    }
}

static void delete_widget(lv_event_t *event)
{
    /* LVGL reads the styles until the end of the deletion, thus the widget must not keep them. */
    remove_part(lv_event_get_current_target_obj(event), lv_event_get_user_data(event));
}

/* Takes the last style from a part. It becomes a plain LVGL part again. */
static void clear_part(lv_obj_t *widget, styled_part_t *styled)
{
    const lv_part_t part = styled->part;
    emp_style_callback_remove(widget, delete_widget, styled);
    remove_part(widget, styled);
    lv_obj_refresh_style(widget, part, LV_STYLE_PROP_ANY);
}

/* Gives a part of a widget the styles in the key. The key has a minimum of one style. */
static emp_result_t set_part(lv_obj_t *widget, lv_part_t part, emp_sheet_key_t *key)
{
    styled_part_t *old_part = find_part(widget, part);
    styled_part_t *styled = old_part != NULL ? old_part : add_part(widget, part);
    if (styled == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    complete_key(widget, part, key);
    const emp_result_t result = use_key(widget, styled, key);
    if (result != EMP_OK && old_part == NULL) {
        clear_part(widget, styled);
    }
    return result;
}

/* Returns the text fields that the children of the widget inherit. */
static emp_text_values_t find_text(lv_obj_t *widget)
{
    const styled_part_t *styled = find_part(widget, LV_PART_MAIN);
    return styled != NULL ? styled->sheet->text : find_inherited_text(widget, LV_PART_MAIN);
}

/* The children follow the new text fields of their parent. */
static void update_children(lv_obj_t *widget, emp_text_values_t old_text)
{
    if (!emp_text_equal(old_text, find_text(widget))) {
        lv_obj_tree_walk(widget, update_widget, NULL);
    }
}

/* --- Public functions --- */

static emp_result_t check_part(const lv_obj_t *widget, lv_part_t part)
{
    const emp_result_t result = emp_check_ui_call();
    if (result != EMP_OK) {
        return result;
    }
    if (widget == NULL) {
        emp_log(EMP_LOG_ERROR, "A style function needs a widget, not NULL.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (part == LV_PART_ANY || ((uint32_t)part & ~(uint32_t)LV_PART_ANY) != 0U) {
        emp_log(EMP_LOG_ERROR, "A style needs one part of a widget, for example LV_PART_KNOB.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return EMP_OK;
}

static emp_result_t check_style(const emp_style_t *style)
{
    if (style == NULL) {
        emp_log(EMP_LOG_ERROR, "A style function needs a style, not NULL.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return EMP_OK;
}

/* The styles that a part gets */
typedef struct new_styles {
    emp_sheet_key_t key;
    emp_shared_style_t *added[EMP_STYLES_MAX]; /* The styles in the key that the part does not have yet. This list is
                                                * their user until a sheet has the key. */
    size_t added_count;
} new_styles_t;

/* Returns false if the key does not have the style. */
static bool move_to_end(emp_sheet_key_t *key, emp_shared_style_t *shared)
{
    size_t place = 0;
    while (place < key->style_count && key->styles[place] != shared) {
        place++;
    }
    if (place == key->style_count) {
        return false;
    }
    for (; place + 1U < key->style_count; place++) {
        key->styles[place] = key->styles[place + 1U];
    }
    key->styles[place] = shared;
    return true;
}

static emp_result_t add_style(new_styles_t *list, const emp_style_t *style)
{
    emp_result_t result = check_style(style);
    if (result == EMP_OK) {
        result = emp_style_check(style);
    }
    if (result != EMP_OK) {
        return result;
    }
    emp_shared_style_t *shared = emp_shared_style_get(style);
    if (shared == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    if (move_to_end(&list->key, shared)) {
        emp_shared_style_release(shared); /* The old sheet or the list is a user already. */
        return EMP_OK;
    }
    if (list->key.style_count == EMP_STYLES_MAX) {
        emp_log(EMP_LOG_ERROR, "The widget has %d styles already, thus it cannot get the style \"%s\".",
                (int)EMP_STYLES_MAX, style->name != NULL ? style->name : "without a name");
        emp_shared_style_release(shared);
        return EMP_ERROR_LIMIT_REACHED;
    }
    list->key.styles[list->key.style_count] = shared;
    list->key.style_count++;
    list->added[list->added_count] = shared;
    list->added_count++;
    return EMP_OK;
}

static emp_result_t apply_to_part(lv_obj_t *widget, lv_part_t part, const emp_style_t *const *styles, size_t count)
{
    emp_result_t result = check_part(widget, part);
    if (result != EMP_OK || count == 0U) {
        return result;
    }
    const styled_part_t *styled = find_part(widget, part);
    new_styles_t list = {0};
    if (styled != NULL) {
        list.key = styled->sheet->key;
    }
    for (size_t i = 0; i < count && result == EMP_OK; i++) {
        result = add_style(&list, styles[i]);
    }
    if (result == EMP_OK) {
        const emp_text_values_t old_text = find_text(widget);
        result = set_part(widget, part, &list.key);
        update_children(widget, old_text);
    }
    for (size_t i = 0; i < list.added_count; i++) {
        emp_shared_style_release(list.added[i]); /* The sheet is a user now. */
    }
    return result;
}

emp_result_t emp_style_apply(lv_obj_t *widget, const emp_style_t *style)
{
    return apply_to_part(widget, LV_PART_MAIN, &style, 1);
}

emp_result_t emp_style_apply_part(lv_obj_t *widget, lv_part_t part, const emp_style_t *style)
{
    return apply_to_part(widget, part, &style, 1);
}

emp_result_t emp_style_apply_list(lv_obj_t *widget, const emp_style_t *const *styles, size_t count)
{
    return apply_to_part(widget, LV_PART_MAIN, styles, count);
}

bool emp_style_has(lv_obj_t *widget, const emp_style_t *style)
{
    emp_style_t copy;
    emp_style_copy(&copy, style);
    for (uint32_t i = 0; i < emp_style_callback_count(widget); i++) {
        const styled_part_t *styled = get_part_at(widget, i);
        const size_t count = styled != NULL ? styled->sheet->key.style_count : 0U;
        for (size_t j = 0; j < count; j++) {
            if (emp_shared_style_has_values(styled->sheet->key.styles[j], &copy)) {
                return true;
            }
        }
    }
    return false;
}

/* Removes the style from one part. Returns EMP_ERROR_INVALID_ARGUMENT if the part does not have it. */
static emp_result_t remove_from_part(lv_obj_t *widget, styled_part_t *styled, const emp_style_t *copy)
{
    const emp_sheet_key_t *old_key = &styled->sheet->key;
    emp_sheet_key_t key = {0};
    for (size_t i = 0; i < old_key->style_count; i++) {
        if (!emp_shared_style_has_values(old_key->styles[i], copy)) {
            key.styles[key.style_count] = old_key->styles[i];
            key.style_count++;
        }
    }
    if (key.style_count == old_key->style_count) {
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (key.style_count > 0U) {
        return set_part(widget, styled->part, &key);
    }
    clear_part(widget, styled);
    return EMP_OK;
}

emp_result_t emp_style_remove(lv_obj_t *widget, const emp_style_t *style)
{
    emp_result_t result = check_part(widget, LV_PART_MAIN);
    if (result == EMP_OK) {
        result = check_style(style);
    }
    if (result != EMP_OK) {
        return result;
    }
    emp_style_t copy;
    emp_style_copy(&copy, style);
    const emp_text_values_t old_text = find_text(widget);
    result = EMP_ERROR_INVALID_ARGUMENT;
    /* The removal of the last style also removes its event, thus the loop goes backward. */
    for (uint32_t i = emp_style_callback_count(widget); i > 0U; i--) {
        styled_part_t *styled = get_part_at(widget, i - 1U);
        const emp_result_t part_result =
            styled != NULL ? remove_from_part(widget, styled, &copy) : EMP_ERROR_INVALID_ARGUMENT;
        if (part_result != EMP_ERROR_INVALID_ARGUMENT && result != EMP_ERROR_OUT_OF_MEMORY) {
            result = part_result;
        }
    }
    update_children(widget, old_text);
    if (result == EMP_ERROR_INVALID_ARGUMENT) {
        emp_log(EMP_LOG_ERROR, "The widget does not have the style \"%s\".",
                style->name != NULL ? style->name : "without a name");
    }
    return result;
}

/* --- Start and stop --- */

emp_result_t emp_style_start(const emp_config_t *config)
{
    (void)config;
    emp_style_check_table();
    const emp_result_t result = emp_layout_start();
    return result == EMP_OK ? emp_transitions_start() : result;
}

static lv_obj_tree_walk_res_t release_widget(lv_obj_t *widget, void *user_data)
{
    (void)user_data;
    for (uint32_t i = emp_style_callback_count(widget); i > 0U; i--) {
        styled_part_t *styled = get_part_at(widget, i - 1U);
        if (styled != NULL) {
            clear_part(widget, styled);
        }
    }
    return LV_OBJ_TREE_WALK_NEXT;
}

void emp_style_stop(void)
{
    /* The windows are closed, but an app can also have displays that it made with LVGL. */
    lv_obj_tree_walk(NULL, release_widget, NULL);
    for (lv_display_t *display = lv_display_get_next(NULL); display != NULL; display = lv_display_get_next(display)) {
        (void)lv_display_remove_event_cb_with_user_data(display, change_display, NULL);
        (void)lv_display_remove_event_cb_with_user_data(display, count_frame, NULL);
    }
    emp_style_callbacks_stop();
    emp_transitions_end();
    (void)emp_motion_set(EMP_MOTION_SYSTEM); /* It cannot fail on the UI thread. */
}
