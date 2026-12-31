/* The dialog component: an overlay with a panel in its center. */

#include "component_private.h"
#include "overlay_private.h"
#include "text_input_private.h"

#include <empennage/dialog.h>
#include <empennage/display.h>
#include <empennage/key.h>
#include <empennage/limits.h>

#include <emp_internal/input.h>
#include <emp_internal/log.h>

#include <math.h>

typedef struct dialog {
    emp_component_t component;
    lv_obj_t *content;        /* NULL: the app deleted it. */
    lv_obj_t *default_button; /* NULL: the dialog has none, or the app deleted it. */
    bool (*on_select)(lv_obj_t *dialog, uint32_t index, void *user_data);
} dialog_t;

static void release(void *data);

static const emp_component_type_t dialog_type = {
    .name = "dialog",
    .role = EMP_ROLE_DIALOG,
    .needs_name = true,
    .data_size = sizeof(dialog_t),
    .create = emp_overlay_create,
    .release = release,
};

/* --- Styles --- */

/* The overlay: it makes the UI behind the dialog darker, and keeps a distance to the edges of the window. */
static const emp_style_t overlay_style = {
    .name = "dialog overlay",
    .w = EMP_FULL, .h = EMP_FULL, .pad = 4, .bg = EMP_OVERLAY,
    .flow = EMP_COLUMN, .justify = EMP_CENTER, .items = EMP_CENTER,
};

/* The top layer of LVGL has no text style, thus the panel sets all of it. */
static const emp_style_t panel_style = {
    .name = "dialog",
    .flow = EMP_COLUMN, .gap = 4, .pad = 6, .w = EMP_FULL, .h = EMP_FIT, .max_h = EMP_FULL,
    .bg = EMP_POPOVER, .radius = EMP_RADIUS_LG, .border = 1, .border_color = EMP_BORDER, .shadow = EMP_SHADOW_LG,
    .font = EMP_FONT_SANS, .text_size = EMP_TEXT_SM, .weight = EMP_WEIGHT_NORMAL,
    .text_color = EMP_POPOVER_FOREGROUND,
};

/* The scrollbar is visible only if the window is too small for the panel. */
static const emp_style_t scrollbar_style = {
    .name = "dialog scrollbar",
    .w = 1.5f, .pad = 1, .radius = EMP_RADIUS_FULL, .bg = EMP_MUTED_FOREGROUND, .bg.opacity = 50,
};

static const emp_style_t variant_styles[] = {
    [EMP_DIALOG_DEFAULT] = {.name = "dialog default", .border_color = EMP_BORDER},
    [EMP_DIALOG_DANGER] = {.name = "dialog danger", .border_color = EMP_DANGER},
};

enum { VARIANT_COUNT = sizeof(variant_styles) / sizeof(variant_styles[0]) };

/* The widths max-w-sm, max-w-lg and max-w-2xl of Tailwind CSS */
static const emp_style_t size_styles[EMP_SIZE_COUNT] = {
    [EMP_SIZE_SM] = {.name = "dialog sm", .max_w = 96},
    [EMP_SIZE_MD] = {.name = "dialog md", .max_w = 128},
    [EMP_SIZE_LG] = {.name = "dialog lg", .max_w = 168},
};

static const emp_style_t header_style = {.name = "dialog header", .flow = EMP_COLUMN, .gap = 2, .w = EMP_FULL,
                                         .h = EMP_FIT};
static const emp_style_t title_styles[VARIANT_COUNT] = {
    [EMP_DIALOG_DEFAULT] = {.name = "dialog title", .w = EMP_FULL, .text_size = EMP_TEXT_LG,
                            .weight = EMP_WEIGHT_SEMIBOLD},
    [EMP_DIALOG_DANGER] = {.name = "dialog danger title", .w = EMP_FULL, .text_size = EMP_TEXT_LG,
                           .weight = EMP_WEIGHT_SEMIBOLD, .text_color = EMP_DANGER},
};
static const emp_style_t text_style = {.name = "dialog text", .w = EMP_FULL, .text_color = EMP_MUTED_FOREGROUND};
static const emp_style_t content_style = {.name = "dialog content", .flow = EMP_COLUMN, .gap = 4, .w = EMP_FULL,
                                          .h = EMP_FIT};
static const emp_style_t buttons_style = {.name = "dialog buttons", .flow = EMP_ROW_WRAP, .justify = EMP_END, .gap = 2,
                                          .w = EMP_FULL, .h = EMP_FIT};

/* --- Behavior --- */

/* The answer of the app to one selection */
typedef struct selection {
    uint32_t index;
    bool closes;
} selection_t;

static void ask_app(lv_event_t *event)
{
    const dialog_t *dialog = lv_event_get_user_data(event);
    selection_t *selection = lv_event_get_param(event);
    if (dialog->on_select != NULL) {
        /* The app can delete the dialog here. The selection is not a part of the dialog. */
        selection->closes = dialog->on_select(lv_event_get_current_target_obj(event), selection->index,
                                              dialog->component.user_data);
    }
}

/* The app gets the selection in an event of the dialog, because the result of the event tells if the app deleted the
 * dialog. */
static void select_index(lv_obj_t *dialog, uint32_t index)
{
    selection_t selection = {.index = index, .closes = true};
    if (lv_obj_send_event(dialog, LV_EVENT_READY, &selection) == LV_RESULT_OK && selection.closes) {
        lv_obj_delete(dialog);
    }
}

static void click_button(lv_obj_t *button, void *user_data)
{
    select_index(emp_overlay_find(button), (uint32_t)(uintptr_t)user_data);
}

static void dismiss(lv_obj_t *dialog, void *data)
{
    (void)data;
    select_index(dialog, EMP_NO_INDEX);
}

/* --- Default button --- */

/* Returns true if Enter has an effect on the widget with the focus. A widget without a role is a widget of LVGL or of the
 * app, and the dialog does not know its keys. */
static bool uses_enter(const lv_obj_t *dialog, const lv_obj_t *focused)
{
    if (focused == NULL || emp_overlay_find(focused) != dialog || lv_obj_get_parent(focused) == dialog) {
        return false; /* No widget has the focus, or the panel has it to scroll. */
    }
    switch (emp_accessibility_role(focused)) {
    case EMP_ROLE_CHECKBOX:
    case EMP_ROLE_SWITCH:
    case EMP_ROLE_SLIDER:
    case EMP_ROLE_TABLE:
        return false;
    case EMP_ROLE_TEXT_INPUT:
        return emp_text_input_uses_enter(focused);
    default:
        return true;
    }
}

/* The user pressed Enter, and the widget with the focus got the key already. */
static void select_default(lv_event_t *event)
{
    const dialog_t *dialog = lv_event_get_user_data(event);
    const lv_obj_t *widget = lv_event_get_current_target_obj(event);
    lv_obj_t *button = dialog->default_button;
    if (lv_event_get_key(event) != LV_KEY_ENTER || button == NULL || lv_obj_has_state(button, LV_STATE_DISABLED) ||
        lv_obj_is_hidden(button) ||
        uses_enter(widget, lv_group_get_focused(emp_display_focus_group(lv_obj_get_display(widget))))) {
        return;
    }
    (void)lv_obj_send_event(button, LV_EVENT_CLICKED, NULL); /* The last step: it can delete the dialog. */
}

/* --- Scroll --- */

/* The user scrolls the panel with the keyboard while the panel has the focus. LVGL skips a disabled widget when it moves
 * the focus. Thus the panel is disabled while it shows all of its content. This state changes nothing that is visible. */
static void update_scroll_stop(lv_event_t *event)
{
    lv_obj_t *panel = lv_event_get_current_target_obj(event);
    const bool scrolls = lv_obj_get_scroll_top(panel) > 0 || lv_obj_get_scroll_bottom(panel) > 0;
    lv_obj_set_state(panel, LV_STATE_DISABLED, !scrolls);
}

static void scroll_with_key(lv_event_t *event)
{
    lv_obj_t *panel = lv_event_get_current_target_obj(event);
    const int32_t line = (int32_t)lroundf(40.0f * emp_display_scale(lv_obj_get_display(panel))); /* as in a browser */
    const int32_t page = LV_MAX(lv_obj_get_content_height(panel) - line, line);
    int32_t distance = 0; /* down */
    switch (lv_event_get_key(event)) {
    case LV_KEY_UP:
        distance = -line;
        break;
    case LV_KEY_DOWN:
        distance = line;
        break;
    case EMP_KEY_PAGE_UP:
        distance = -page;
        break;
    case EMP_KEY_PAGE_DOWN:
        distance = page;
        break;
    case LV_KEY_HOME:
        distance = -lv_obj_get_scroll_top(panel);
        break;
    case LV_KEY_END:
        distance = lv_obj_get_scroll_bottom(panel);
        break;
    default:
        break;
    }
    lv_obj_scroll_by_bounded(panel, 0, -distance, LV_ANIM_OFF);
}

/* The panel is the first stop of Tab in the dialog. */
static emp_result_t add_scroll_keys(lv_obj_t *panel)
{
    lv_obj_set_scroll_with_arrow(panel, false); /* LVGL has no page keys, and its steps are different. */
    lv_obj_add_state(panel, LV_STATE_DISABLED);
    if (lv_obj_add_event_cb(panel, update_scroll_stop, LV_EVENT_LAYOUT_CHANGED, NULL) == NULL ||
        lv_obj_add_event_cb(panel, update_scroll_stop, LV_EVENT_SIZE_CHANGED, NULL) == NULL ||
        lv_obj_add_event_cb(panel, scroll_with_key, LV_EVENT_KEY, NULL) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    return emp_component_join_focus(panel);
}

/* --- Content --- */

/* An empty content area is hidden, or the gaps of the panel would show it. */
static void show_content(lv_event_t *event)
{
    lv_obj_t *content = lv_event_get_current_target_obj(event);
    lv_obj_set_hidden(content, lv_obj_get_child_count(content) == 0U);
}

/* The user data is the pointer to the part in the data of the dialog. */
static void forget_part(lv_event_t *event)
{
    lv_obj_t **part = lv_event_get_user_data(event);
    *part = NULL;
}

static void release(void *data)
{
    const dialog_t *dialog = data;
    /* LVGL deletes the parts after the data. The callback is always there. */
    if (dialog->content != NULL) {
        (void)lv_obj_remove_event_cb(dialog->content, forget_part);
    }
    if (dialog->default_button != NULL) {
        (void)lv_obj_remove_event_cb(dialog->default_button, forget_part);
    }
}

/* --- Create --- */

/* LVGL cuts the children at the edge of the part. A widget at the edge needs space for its focus ring: 2 logical pixels
 * and a distance of 2. */
static void add_ring_space(lv_event_t *event)
{
    const lv_display_t *display = lv_obj_get_display(lv_event_get_current_target_obj(event));
    lv_event_set_ext_draw_size(event, (int32_t)ceilf(4.0f * emp_display_scale(display)));
}

/* Makes a part of the panel. A click on it goes to the panel. */
static emp_result_t add_part(lv_obj_t *parent, const emp_style_t *style, lv_obj_t **part)
{
    *part = lv_obj_create(parent);
    if (*part == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    emp_component_make_part(*part);
    lv_obj_set_overflow_visible(*part, true);
    if (lv_obj_add_event_cb(*part, add_ring_space, LV_EVENT_REFR_EXT_DRAW_SIZE, NULL) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_refresh_ext_draw_size(*part);
    return emp_style_apply(*part, style);
}

static emp_result_t add_label(lv_obj_t *parent, const char *text, const emp_style_t *style)
{
    return text != NULL && text[0] != '\0' ? emp_component_add_label(parent, text, style) : EMP_OK;
}

static emp_result_t add_header(lv_obj_t *panel, const emp_dialog_desc_t *desc)
{
    if ((desc->title == NULL || desc->title[0] == '\0') && (desc->text == NULL || desc->text[0] == '\0')) {
        return EMP_OK;
    }
    lv_obj_t *header = NULL;
    emp_result_t result = add_part(panel, &header_style, &header);
    if (result == EMP_OK) {
        result = add_label(header, desc->title, &title_styles[desc->variant]);
    }
    return result == EMP_OK ? add_label(header, desc->text, &text_style) : result;
}

static emp_result_t add_content(lv_obj_t *panel, dialog_t *dialog)
{
    lv_obj_t *content = NULL;
    const emp_result_t result = add_part(panel, &content_style, &content);
    if (result != EMP_OK) {
        return result;
    }
    lv_obj_set_hidden(content, true);
    if (lv_obj_add_event_cb(content, show_content, LV_EVENT_CHILD_CHANGED, NULL) == NULL ||
        lv_obj_add_event_cb(content, forget_part, LV_EVENT_DELETE, &dialog->content) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    dialog->content = content;
    return EMP_OK;
}

static emp_result_t set_default(lv_obj_t *widget, dialog_t *dialog, lv_obj_t *button)
{
    if (lv_obj_add_event_cb(widget, select_default, LV_EVENT_KEY, dialog) == NULL ||
        lv_obj_add_event_cb(button, forget_part, LV_EVENT_DELETE, &dialog->default_button) == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    dialog->default_button = button;
    emp_overlay_take_enter(widget);
    return EMP_OK;
}

static emp_result_t add_buttons(lv_obj_t *panel, dialog_t *dialog, const emp_dialog_desc_t *desc)
{
    if (desc->button_count == 0U) {
        return EMP_OK;
    }
    lv_obj_t *row = NULL;
    emp_result_t result = add_part(panel, &buttons_style, &row);
    for (uint32_t i = 0; i < desc->button_count && result == EMP_OK; i++) {
        lv_obj_t *button = emp_button_create(row, &(emp_button_desc_t){
                                                            .text = desc->buttons[i].text,
                                                            .variant = desc->buttons[i].variant,
                                                            .on_click = click_button,
                                                            .user_data = (void *)(uintptr_t)i,
                                                        });
        result = button != NULL ? EMP_OK : emp_last_error();
        if (result == EMP_OK && desc->buttons[i].is_default) {
            result = set_default(lv_obj_get_parent(panel), dialog, button);
        }
    }
    return result;
}

/* The panel scrolls if the window is too small. A click on it is not a click beside the dialog. */
static emp_result_t add_panel(lv_obj_t *widget, const emp_dialog_desc_t *desc, lv_obj_t **panel)
{
    const emp_style_t *const styles[] = {&emp_focus_ring, &panel_style, &variant_styles[desc->variant],
                                         &size_styles[desc->size]};
    *panel = lv_obj_create(widget);
    if (*panel == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_remove_style_all(*panel);
    lv_obj_set_scroll_dir(*panel, LV_DIR_VER);
    lv_obj_set_click_focusable(*panel, false); /* The focus stays where it is. */
    emp_result_t result = emp_style_apply_part(*panel, LV_PART_SCROLLBAR, &scrollbar_style);
    if (result == EMP_OK) {
        result = emp_component_set_styles(*panel, &dialog_type, styles, 4, desc->style);
    }
    return result == EMP_OK ? add_scroll_keys(*panel) : result;
}

static emp_result_t check_buttons(const emp_dialog_desc_t *desc)
{
    if (desc->button_count > 0U && desc->buttons == NULL) {
        emp_log(EMP_LOG_ERROR, "The descriptor of a dialog has a button_count, but no buttons.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    uint32_t defaults = 0;
    for (uint32_t i = 0; i < desc->button_count; i++) {
        defaults += desc->buttons[i].is_default ? 1U : 0U;
    }
    if (defaults > 1U) {
        emp_log(EMP_LOG_ERROR, "A dialog has %u buttons with is_default. Only one is possible.", (unsigned int)defaults);
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    return EMP_OK;
}

static emp_result_t check(const lv_obj_t *parent, const emp_dialog_desc_t *desc)
{
    emp_result_t result = emp_component_check(&dialog_type, parent);
    if (result == EMP_OK) {
        result = emp_component_check_enum(&dialog_type, "variant", (uint32_t)desc->variant, VARIANT_COUNT);
    }
    if (result == EMP_OK) {
        result = emp_component_check_enum(&dialog_type, "size", (uint32_t)desc->size, EMP_SIZE_COUNT);
    }
    if (result == EMP_OK) {
        result = emp_component_check_limit(&dialog_type, "button_count", desc->button_count, EMP_DIALOG_BUTTONS_MAX);
    }
    return result == EMP_OK ? check_buttons(desc) : result;
}

static emp_result_t set_up(lv_obj_t *widget, const emp_dialog_desc_t *desc)
{
    dialog_t *dialog = emp_component_data(widget, &dialog_type);
    dialog->on_select = desc->on_select;
    lv_obj_t *panel = NULL;
    emp_result_t result = emp_style_apply(widget, &overlay_style);
    if (result == EMP_OK) {
        result = lv_obj_add_event_cb(widget, ask_app, LV_EVENT_READY, dialog) != NULL ? EMP_OK
                                                                                     : EMP_ERROR_OUT_OF_MEMORY;
    }
    if (result == EMP_OK) {
        result = add_panel(widget, desc, &panel);
    }
    if (result == EMP_OK) {
        result = add_header(panel, desc);
    }
    if (result == EMP_OK) {
        result = add_content(panel, dialog);
    }
    return result == EMP_OK ? add_buttons(panel, dialog, desc) : result;
}

/* The dialog gets the keyboard, and then its default button gets the focus. */
static emp_result_t open(lv_obj_t *widget, const emp_dialog_desc_t *desc)
{
    const dialog_t *dialog = emp_component_data(widget, &dialog_type);
    lv_obj_t *button = desc->variant != EMP_DIALOG_DANGER ? dialog->default_button : NULL;
    const lv_display_t *display = lv_obj_get_display(widget);
    const lv_group_t *group = emp_overlay_focus_group(widget);
    const emp_result_t result = emp_overlay_open(widget, desc->dismissible ? dismiss : NULL, NULL);
    /* The widget behind the dialog lost the focus. A callback of the app for this can delete the dialog, and a different
     * group is then active. */
    if (result == EMP_OK && button != NULL && group != NULL && emp_display_focus_group(display) == group) {
        lv_group_focus_obj(button);
    }
    return result;
}

lv_obj_t *emp_dialog_create(lv_obj_t *parent, const emp_dialog_desc_t *desc)
{
    const emp_dialog_desc_t used = desc != NULL ? *desc : (emp_dialog_desc_t){0};
    emp_result_t result = check(parent, &used);
    if (result != EMP_OK) {
        return emp_component_fail(result);
    }
    lv_obj_t *widget = emp_component_create(&dialog_type, parent);
    if (widget == NULL) {
        return NULL;
    }
    const emp_component_desc_t common = {
        .accessible_name = used.accessible_name != NULL ? used.accessible_name : used.title,
        .user_data = used.user_data,
    };
    /* The dialog gets the keyboard only after all steps that can fail for a wrong descriptor. */
    if (emp_component_finish(widget, &common, set_up(widget, &used)) == NULL) {
        return NULL;
    }
    result = open(widget, &used);
    if (result != EMP_OK) {
        lv_obj_delete(widget);
        return emp_component_fail(result);
    }
    return widget;
}

/* --- Use --- */

lv_obj_t *emp_dialog_content(const lv_obj_t *dialog)
{
    const dialog_t *data = emp_component_data(dialog, &dialog_type);
    return data != NULL ? data->content : NULL;
}

emp_result_t emp_dialog_close(lv_obj_t *dialog)
{
    if (emp_component_data(dialog, &dialog_type) == NULL) {
        return emp_component_data_error();
    }
    lv_obj_delete(dialog);
    return EMP_OK;
}
