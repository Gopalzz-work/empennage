/* The tabs component: a tab list, and one panel for each tab.
 *
 * Only the tab list is in the focus group, thus its place in the Tab order never changes. One tab copies the focus states
 * of the list and shows the ring. */

#include "component_private.h"

#include <emp_internal/component_value.h>
#include <emp_internal/log.h>
#include <emp_internal/memory.h>
#include <emp_internal/style.h>
#include <empennage/limits.h>
#include <empennage/tabs.h>

/* An app can delete each widget, for example with lv_obj_clean. The pointer is then NULL. */
typedef struct tab {
    lv_obj_t *button; /* the part of the tab list that the user clicks */
    lv_obj_t *panel;
    bool disabled;
} tab_t;

typedef struct tabs {
    emp_component_t component; /* always the first member */
    lv_obj_t *widget;
    lv_obj_t *list;
    tab_t *tabs;
    uint32_t count;
    uint32_t selected; /* EMP_NO_INDEX if count is 0 */
    emp_tabs_variant_t variant;
    emp_style_t *selected_style; /* a copy of selected_tab_style. NULL: none */
    bool must_scroll; /* The list has a new size. After its layout, it must show the selected tab. */
    void (*on_change)(lv_obj_t *tabs, uint32_t index, void *user_data);
} tabs_t;

static void release(void *data);

static const emp_component_type_t tabs_type = {
    .name = "tabs component",
    .role = EMP_ROLE_TABS,
    .focusable = false, /* The tab list joins the focus group in place of the component. */
    .needs_name = true,
    .data_size = sizeof(tabs_t),
    .create = lv_obj_create,
    .release = release,
};

/* --- Styles --- */

static const emp_style_t base_style = {.name = "tabs", .flow = EMP_COLUMN, .gap = 4, .w = EMP_FULL, .h = EMP_FIT};

static const emp_style_t panel_style = {.name = "tabs panel", .w = EMP_FULL, .h = EMP_FIT};

static const emp_style_t button_style = {
    .name = "tab",
    .flow = EMP_ROW, .items = EMP_CENTER, .justify = EMP_CENTER, .w = EMP_FIT,
    .min_w = EMP_TARGET_MIN, .min_h = EMP_TARGET_MIN,
    .weight = EMP_WEIGHT_MEDIUM, .transition = EMP_TRANSITION_COLORS,
    .bg = EMP_TRANSPARENT, .text_color = EMP_MUTED_FOREGROUND,
    .hover = {.bg = EMP_ACCENT, .bg.mix = 5, .text_color = EMP_ACCENT_FOREGROUND},
    .pressed = {.bg = EMP_ACCENT, .bg.mix = 15, .text_color = EMP_ACCENT_FOREGROUND},
    .disabled = {.bg = EMP_TRANSPARENT, .text_color = EMP_MUTED_FOREGROUND, .text_color.opacity = 50},
};

static const emp_style_t size_styles[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "tab sm", .h = EMP_COMPONENT_HEIGHT_SM, .pad_x = 3, .text_size = EMP_TEXT_SM},
    [EMP_SIZE_MD] = {.name = "tab md", .h = EMP_COMPONENT_HEIGHT_MD, .pad_x = 4, .text_size = EMP_TEXT_SM},
    [EMP_SIZE_LG] = {.name = "tab lg", .h = EMP_COMPONENT_HEIGHT_LG, .pad_x = 5, .text_size = EMP_TEXT_BASE},
};

typedef struct look {
    emp_style_t list;
    emp_style_t button;
    emp_style_t selected; /* It comes after all other styles of the selected tab. */
} look_t;

/* The list scrolls, thus LVGL cuts all that is outside of it. The ring of a pill is in the padding of the list, and the
 * ring of an underlined tab is inside the tab. */
static const look_t looks[] = {
    [EMP_TABS_UNDERLINE] = {
        .list = {.name = "tab list underline", .flow = EMP_ROW, .w = EMP_FULL, .h = EMP_FIT,
                 .border = 1, .border_sides = EMP_SIDE_BOTTOM, .border_color = EMP_BORDER},
        .button = {.name = "tab underline", .border = 2, .border_sides = EMP_SIDE_BOTTOM,
                   .border_color = EMP_TRANSPARENT,
                   .focus = {.outline = 2, .outline_offset = -2, .outline_color = EMP_RING}},
        .selected = {.name = "tab underline selected", .text_color = EMP_FOREGROUND, .border_color = EMP_PRIMARY,
                     .disabled = {.text_color = EMP_FOREGROUND, .text_color.opacity = 50,
                                  .border_color = EMP_PRIMARY, .border_color.opacity = 50}},
    },
    [EMP_TABS_PILL] = {
        .list = {.name = "tab list pill", .flow = EMP_ROW, .gap = 1, .pad = 1, .w = EMP_FULL, .h = EMP_FIT},
        .button = {.name = "tab pill", .radius = EMP_RADIUS_FULL,
                   .focus = {.outline = 2, .outline_offset = 2, .outline_color = EMP_RING}},
        .selected = {.name = "tab pill selected", .bg = EMP_PRIMARY, .text_color = EMP_PRIMARY_FOREGROUND,
                     .hover = {.bg = EMP_PRIMARY, .bg.mix = 15, .text_color = EMP_PRIMARY_FOREGROUND},
                     .pressed = {.bg = EMP_PRIMARY, .bg.mix = 30, .text_color = EMP_PRIMARY_FOREGROUND},
                     .disabled = {.bg = EMP_PRIMARY, .bg.opacity = 50, .text_color = EMP_PRIMARY_FOREGROUND}},
    },
};

enum { VARIANT_COUNT = sizeof(looks) / sizeof(looks[0]) };

/* --- Find a tab --- */

/* After the last tab comes the first one. */
static uint32_t neighbor(const tabs_t *tabs, uint32_t index, bool forward)
{
    if (forward) {
        return index + 1U < tabs->count ? index + 1U : 0U;
    }
    return index > 0U ? index - 1U : tabs->count - 1U;
}

/* Returns the first tab from this index that is not disabled, or EMP_NO_INDEX. */
static uint32_t find_enabled(const tabs_t *tabs, uint32_t index, bool forward)
{
    for (uint32_t i = 0; i < tabs->count; i++) {
        if (!tabs->tabs[index].disabled) {
            return index;
        }
        index = neighbor(tabs, index, forward);
    }
    return EMP_NO_INDEX;
}

/* The tab that shows the focus of the list. It is the selected tab, if that one is not disabled. */
static uint32_t focus_index(const tabs_t *tabs)
{
    return find_enabled(tabs, tabs->selected, true);
}

/* --- States --- */

static void copy_focus(const tabs_t *tabs)
{
    const uint32_t focus = focus_index(tabs);
    for (uint32_t i = 0; i < tabs->count; i++) {
        lv_obj_t *button = tabs->tabs[i].button;
        if (button != NULL) {
            const bool may_show = i == focus && tabs->list != NULL;
            lv_obj_set_state(button, LV_STATE_FOCUSED, may_show && lv_obj_has_state(tabs->list, LV_STATE_FOCUSED));
            lv_obj_set_state(button, LV_STATE_FOCUS_KEY, may_show && lv_obj_has_state(tabs->list, LV_STATE_FOCUS_KEY));
        }
    }
}

/* A disabled list is no stop for the Tab key and gets no keys. */
static void update_disabled(const tabs_t *tabs)
{
    const bool all_disabled = lv_obj_has_state(tabs->widget, LV_STATE_DISABLED);
    for (uint32_t i = 0; i < tabs->count; i++) {
        if (tabs->tabs[i].button != NULL) {
            lv_obj_set_state(tabs->tabs[i].button, LV_STATE_DISABLED, all_disabled || tabs->tabs[i].disabled);
        }
    }
    if (tabs->list != NULL) {
        lv_obj_set_state(tabs->list, LV_STATE_DISABLED, all_disabled || focus_index(tabs) == EMP_NO_INDEX);
    }
}

static void change_state(lv_event_t *event)
{
    update_disabled(lv_event_get_user_data(event));
}

/* --- Scroll --- */

static void scroll_to_tab(const tabs_t *tabs, uint32_t index)
{
    if (tabs->list != NULL && index < tabs->count && tabs->tabs[index].button != NULL) {
        lv_obj_readjust_scroll(tabs->list, LV_ANIM_OFF); /* A wider list has no empty space at its end. */
        lv_obj_scroll_to_view(tabs->tabs[index].button, LV_ANIM_OFF);
    }
}

static void change_list_size(lv_event_t *event)
{
    tabs_t *tabs = lv_event_get_user_data(event);
    tabs->must_scroll = true;
}

/* The tabs have their new positions. A new layout without a new size, for example after a hover, does not move the list:
 * the user can have scrolled it. */
static void change_list_layout(lv_event_t *event)
{
    tabs_t *tabs = lv_event_get_user_data(event);
    if (tabs->must_scroll) {
        tabs->must_scroll = false;
        scroll_to_tab(tabs, tabs->selected);
    }
}

static void change_list_state(lv_event_t *event)
{
    const tabs_t *tabs = lv_event_get_user_data(event);
    const lv_state_t *old_state = lv_event_get_param(event);
    const bool had_ring = ((unsigned int)*old_state & (unsigned int)LV_STATE_FOCUS_KEY) != 0U;
    copy_focus(tabs);
    if (!had_ring && lv_obj_has_state(lv_event_get_current_target_obj(event), LV_STATE_FOCUS_KEY)) {
        scroll_to_tab(tabs, focus_index(tabs));
    }
}

/* --- Select --- */

static void set_panel_hidden(const tab_t *tab, bool hidden)
{
    if (tab->panel != NULL) {
        lv_obj_set_hidden(tab->panel, hidden);
    }
}

/* After an error, the tab has all styles. */
static emp_result_t remove_styles(lv_obj_t *button, const emp_style_t *const *styles, size_t count)
{
    emp_result_t result = EMP_OK;
    size_t rest = count;
    while (rest > 0U && result == EMP_OK) {
        result = emp_style_remove(button, styles[rest - 1U]);
        rest -= result == EMP_OK ? 1U : 0U;
    }
    if (rest > 0U && rest < count) {
        (void)emp_style_apply_list(button, &styles[rest], count - rest); /* The first error is the result. */
    }
    return result;
}

/* The styles of the selected tab must be its last ones. After an error, the tabs do not change. */
static emp_result_t move_selected_style(const tabs_t *tabs, const tab_t *from, const tab_t *to)
{
    const emp_style_t *const styles[] = {&looks[tabs->variant].selected, tabs->selected_style};
    const size_t count = tabs->selected_style != NULL ? 2U : 1U;
    emp_result_t result = to->button != NULL ? emp_style_apply_list(to->button, styles, count) : EMP_OK;
    if (result == EMP_OK && from->button != NULL) {
        result = remove_styles(from->button, styles, count);
        if (result != EMP_OK && to->button != NULL) {
            (void)remove_styles(to->button, styles, count);
        }
    }
    return result;
}

static emp_result_t select_tab(tabs_t *tabs, uint32_t index)
{
    if (index == tabs->selected) {
        return EMP_OK;
    }
    const tab_t *from = &tabs->tabs[tabs->selected];
    const tab_t *to = &tabs->tabs[index];
    const emp_result_t result = move_selected_style(tabs, from, to);
    if (result != EMP_OK) {
        return result;
    }
    tabs->selected = index;
    set_panel_hidden(from, true);
    set_panel_hidden(to, false);
    copy_focus(tabs);
    if (tabs->list != NULL) {
        lv_obj_update_layout(tabs->list);
    }
    scroll_to_tab(tabs, index);
    return EMP_OK;
}

static void select_for_user(tabs_t *tabs, uint32_t index)
{
    if (index >= tabs->count || index == tabs->selected) {
        return;
    }
    if (select_tab(tabs, index) != EMP_OK) {
        emp_log(EMP_LOG_ERROR, "The tabs component cannot select a tab, because there is no memory.");
        return;
    }
    if (tabs->on_change != NULL) {
        /* The app can delete the component here, thus this is the last step. */
        tabs->on_change(tabs->widget, index, tabs->component.user_data);
    }
}

/* --- Input --- */

/* The focus goes to the tab list, because a tab is not in the focus group. */
static void press_tab(lv_event_t *event)
{
    const tabs_t *tabs = lv_event_get_user_data(event);
    if (tabs->list != NULL) {
        /* A callback of the app for the old focus can delete the component, thus this is the last step. */
        lv_group_focus_obj(tabs->list);
    }
}

static void click_tab(lv_event_t *event)
{
    tabs_t *tabs = lv_event_get_user_data(event);
    const lv_obj_t *button = lv_event_get_current_target_obj(event);
    uint32_t index = 0;
    while (index < tabs->count && tabs->tabs[index].button != button) {
        index++;
    }
    select_for_user(tabs, index);
}

/* Enter or Space. The tab with the focus is different from the selected tab only if the selected tab is disabled. */
static void click_list(lv_event_t *event)
{
    tabs_t *tabs = lv_event_get_user_data(event);
    select_for_user(tabs, focus_index(tabs));
}

/* Returns EMP_NO_INDEX for a key that selects no tab. */
static uint32_t target_of_key(const tabs_t *tabs, uint32_t key)
{
    const uint32_t focus = focus_index(tabs);
    if (focus == EMP_NO_INDEX) {
        return EMP_NO_INDEX;
    }
    switch (key) {
    case LV_KEY_LEFT:
        return find_enabled(tabs, neighbor(tabs, focus, false), false);
    case LV_KEY_RIGHT:
        return find_enabled(tabs, neighbor(tabs, focus, true), true);
    case LV_KEY_HOME:
        return find_enabled(tabs, 0, true);
    case LV_KEY_END:
        return find_enabled(tabs, tabs->count - 1U, false);
    default:
        return EMP_NO_INDEX;
    }
}

static void press_key(lv_event_t *event)
{
    tabs_t *tabs = lv_event_get_user_data(event);
    lv_obj_t *list = lv_event_get_current_target_obj(event);
    const uint32_t index = target_of_key(tabs, lv_event_get_key(event));
    if (index != EMP_NO_INDEX) {
        /* The focus can come from a click, which shows no ring. */
        lv_obj_add_state(list, LV_STATE_FOCUS_KEY);
        lv_obj_scroll_to_view_recursive(list, LV_ANIM_OFF);
        select_for_user(tabs, index);
    }
}

/* --- Parts --- */

static void forget_part(lv_event_t *event)
{
    tabs_t *tabs = lv_event_get_user_data(event);
    const lv_obj_t *part = lv_event_get_current_target_obj(event);
    if (tabs->list == part) {
        tabs->list = NULL;
    }
    for (uint32_t i = 0; i < tabs->count; i++) {
        tab_t *tab = &tabs->tabs[i];
        tab->button = tab->button != part ? tab->button : NULL;
        tab->panel = tab->panel != part ? tab->panel : NULL;
    }
}

/* LVGL deletes the parts after the data, and sends more events to them. */
static void detach(lv_obj_t *part, tabs_t *tabs)
{
    if (part != NULL) {
        (void)lv_obj_remove_event_cb_with_user_data(part, NULL, tabs); /* NULL: all callbacks with this data */
    }
}

static void release(void *data)
{
    tabs_t *tabs = data;
    detach(tabs->list, tabs);
    for (uint32_t i = 0; i < tabs->count; i++) {
        detach(tabs->tabs[i].button, tabs);
        detach(tabs->tabs[i].panel, tabs);
    }
    emp_free(tabs->selected_style);
    emp_free(tabs->tabs);
}

/* Makes a widget without behavior. place is the member of the data. If there is no memory, the caller deletes the
 * component with all parts. */
static emp_result_t add_part(lv_obj_t *parent, tabs_t *tabs, lv_obj_t **place)
{
    lv_obj_t *part = lv_obj_create(parent);
    if (part == NULL || lv_obj_add_event_cb(part, forget_part, LV_EVENT_DELETE, tabs) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    *place = part;
    emp_component_make_part(part);
    return EMP_OK;
}

static emp_result_t add_list(tabs_t *tabs)
{
    emp_result_t result = add_part(tabs->widget, tabs, &tabs->list);
    if (result == EMP_OK) {
        result = emp_style_apply(tabs->list, &looks[tabs->variant].list);
    }
    if (result != EMP_OK) {
        return result;
    }
    lv_obj_t *list = tabs->list;
    lv_obj_set_scrollable(list, true);
    lv_obj_set_scroll_dir(list, LV_DIR_HOR);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_with_arrow(list, false); /* The arrow keys select a tab. */
    const bool added = lv_obj_add_event_cb(list, change_list_size, LV_EVENT_SIZE_CHANGED, tabs) != NULL &&
                       lv_obj_add_event_cb(list, change_list_layout, LV_EVENT_LAYOUT_CHANGED, tabs) != NULL &&
                       lv_obj_add_event_cb(list, change_list_state, LV_EVENT_STATE_CHANGED, tabs) != NULL &&
                       lv_obj_add_event_cb(list, press_key, LV_EVENT_KEY, tabs) != NULL;
    return added ? emp_component_on_click(list, click_list, tabs) : EMP_ERROR_OUT_OF_MEMORY;
}

static emp_result_t apply_button_styles(const tabs_t *tabs, uint32_t index, const emp_tabs_desc_t *desc)
{
    const look_t *look = &looks[tabs->variant];
    const emp_style_t *styles[6] = {&button_style, &look->button, &size_styles[desc->size]};
    size_t count = 3;
    if (desc->tab_style != NULL) {
        styles[count] = desc->tab_style;
        count++;
    }
    if (index == tabs->selected) {
        styles[count] = &look->selected;
        count++;
    }
    if (index == tabs->selected && tabs->selected_style != NULL) {
        styles[count] = tabs->selected_style;
        count++;
    }
    return emp_style_apply_list(tabs->tabs[index].button, styles, count);
}

static emp_result_t add_button(tabs_t *tabs, uint32_t index, const char *text, const emp_tabs_desc_t *desc)
{
    emp_result_t result = add_part(tabs->list, tabs, &tabs->tabs[index].button);
    if (result != EMP_OK) {
        return result;
    }
    lv_obj_t *button = tabs->tabs[index].button;
    lv_obj_set_clickable(button, true);
    lv_obj_set_click_focusable(button, false);
    result = apply_button_styles(tabs, index, desc);
    if (result == EMP_OK) {
        result = emp_component_add_label(button, text != NULL ? text : "", NULL);
    }
    if (result == EMP_OK && lv_obj_add_event_cb(button, press_tab, LV_EVENT_PRESSED, tabs) == NULL) {
        result = EMP_ERROR_OUT_OF_MEMORY;
    }
    return result == EMP_OK ? emp_component_on_click(button, click_tab, tabs) : result;
}

static emp_result_t add_panel(tabs_t *tabs, uint32_t index)
{
    const emp_result_t result = add_part(tabs->widget, tabs, &tabs->tabs[index].panel);
    if (result != EMP_OK) {
        return result;
    }
    set_panel_hidden(&tabs->tabs[index], index != tabs->selected);
    return emp_style_apply(tabs->tabs[index].panel, &panel_style);
}

/* --- Create --- */

static emp_result_t check_tabs(const emp_tabs_desc_t *desc)
{
    if (desc->tab_count > 0U && desc->tabs == NULL) {
        emp_log(EMP_LOG_ERROR, "The descriptor of a tabs component has a tab_count, but the field tabs is NULL.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    if (desc->selected >= desc->tab_count && desc->selected != 0U) {
        emp_log(EMP_LOG_ERROR, "The descriptor of a tabs component has %u tabs, thus the field selected cannot be %u.",
                (unsigned int)desc->tab_count, (unsigned int)desc->selected);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return EMP_OK;
}

static emp_result_t check(const lv_obj_t *parent, const emp_tabs_desc_t *desc)
{
    emp_result_t result = emp_component_check(&tabs_type, parent);
    if (result == EMP_OK) {
        result = emp_component_check_enum(&tabs_type, "variant", (uint32_t)desc->variant, VARIANT_COUNT);
    }
    if (result == EMP_OK) {
        result = emp_component_check_enum(&tabs_type, "size", (uint32_t)desc->size, EMP_SIZE_COUNT);
    }
    if (result == EMP_OK) {
        result = emp_component_check_limit(&tabs_type, "tab_count", desc->tab_count, EMP_TABS_MAX);
    }
    return result == EMP_OK ? check_tabs(desc) : result;
}

static emp_result_t add_tabs(tabs_t *tabs, const emp_tabs_desc_t *desc)
{
    if (desc->tab_count == 0U) {
        return EMP_OK;
    }
    tabs->tabs = emp_alloc_zeroed(desc->tab_count, sizeof(*tabs->tabs));
    if (tabs->tabs == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    tabs->count = desc->tab_count;
    if (desc->selected_tab_style != NULL) {
        tabs->selected_style = emp_alloc(sizeof(*tabs->selected_style));
        if (tabs->selected_style == NULL) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
        *tabs->selected_style = *desc->selected_tab_style;
    }
    emp_result_t result = EMP_OK;
    for (uint32_t i = 0; i < tabs->count && result == EMP_OK; i++) {
        const char *text = desc->tabs[i].text;
        if (text == NULL || text[0] == '\0') {
            emp_log(EMP_LOG_WARNING, "Tab %u of a tabs component has no text.", (unsigned int)i);
        }
        tabs->tabs[i].disabled = desc->tabs[i].disabled;
        result = add_button(tabs, i, text, desc);
        if (result == EMP_OK) {
            result = add_panel(tabs, i);
        }
    }
    return result;
}

static emp_result_t set_up(lv_obj_t *widget, const emp_tabs_desc_t *desc)
{
    const emp_style_t *const styles[] = {&base_style};
    tabs_t *tabs = emp_component_data(widget, &tabs_type);
    tabs->widget = widget;
    tabs->variant = desc->variant;
    tabs->selected = desc->tab_count > 0U ? desc->selected : EMP_NO_INDEX;
    tabs->on_change = desc->on_change;
    lv_obj_set_clickable(widget, false);
    emp_result_t result = emp_component_set_styles(widget, &tabs_type, styles, 1, desc->style);
    if (result == EMP_OK) {
        result = add_list(tabs);
    }
    if (result == EMP_OK) {
        result = add_tabs(tabs, desc);
    }
    if (result == EMP_OK && lv_obj_add_event_cb(widget, change_state, LV_EVENT_STATE_CHANGED, tabs) == NULL) {
        result = EMP_ERROR_OUT_OF_MEMORY;
    }
    if (result != EMP_OK) {
        return result;
    }
    update_disabled(tabs); /* Tab skips a list in which all tabs are disabled. */
    return emp_component_join_focus(tabs->list);
}

lv_obj_t *emp_tabs_create(lv_obj_t *parent, const emp_tabs_desc_t *desc)
{
    const emp_tabs_desc_t used = desc != NULL ? *desc : (emp_tabs_desc_t){0};
    const emp_result_t result = check(parent, &used);
    if (result != EMP_OK) {
        return emp_component_fail(result);
    }
    lv_obj_t *widget = emp_component_create(&tabs_type, parent);
    if (widget == NULL) {
        return NULL;
    }
    const emp_component_desc_t common = {.accessible_name = used.accessible_name, .user_data = used.user_data};
    return emp_component_finish(widget, &common, set_up(widget, &used));
}

/* --- Set and get --- */

lv_obj_t *emp_tabs_panel(const lv_obj_t *tabs, uint32_t index)
{
    const tabs_t *data = emp_component_data(tabs, &tabs_type);
    return data != NULL && index < data->count ? data->tabs[index].panel : NULL;
}

emp_result_t emp_tabs_set_selected(lv_obj_t *tabs, uint32_t index)
{
    tabs_t *data = emp_component_data(tabs, &tabs_type);
    if (data == NULL) {
        return emp_component_data_error();
    }
    if (index >= data->count) {
        emp_log(EMP_LOG_ERROR, "A tabs component with %u tabs has no tab with the index %u.", (unsigned int)data->count,
                (unsigned int)index);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return select_tab(data, index);
}

uint32_t emp_tabs_selected(const lv_obj_t *tabs)
{
    const tabs_t *data = emp_component_data(tabs, &tabs_type);
    return data != NULL ? data->selected : EMP_NO_INDEX;
}

/* --- For the MCP server --- */

const char *emp_tabs_selected_text(const lv_obj_t *tabs)
{
    const tabs_t *data = emp_component_data(tabs, &tabs_type);
    const lv_obj_t *button = data != NULL && data->selected < data->count ? data->tabs[data->selected].button : NULL;
    const lv_obj_t *label = button != NULL ? lv_obj_get_child(button, 0) : NULL;
    return label != NULL && lv_obj_check_type(label, &lv_label_class) ? lv_label_get_text(label) : "";
}
