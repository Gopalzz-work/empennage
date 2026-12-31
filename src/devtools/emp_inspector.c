/* The inspector: its key, the selection of a widget and its overlay.
 *
 * The overlay is on the system layer of the display, thus it is not a child of a screen of the app, and it is in no
 * focus group. The inspector reads the input before LVGL. A widget that catches the mouse would end the hover state of
 * the widget below it. The selected widget gets only an event callback for its deletion. */

#include "inspector_private.h"

#include <emp_internal/core.h>
#include <emp_internal/input.h>
#include <emp_internal/log.h>
#include <empennage/devtools.h>
#include <empennage/key.h>
#include <empennage/post.h>
#include <empennage/style.h>
#include <empennage/window.h>

#include <string.h>

typedef struct overlay {
    lv_obj_t *root; /* NULL: the inspector is closed. */
    lv_obj_t *box;  /* It covers the display and draws the areas of the selected widget. */
    lv_obj_t *panel;
    lv_obj_t *header;
    lv_obj_t *names;
    lv_obj_t *values;
    lv_obj_t *sources;
} overlay_t;

typedef struct inspector {
    uint32_t key;
    emp_window_t *window; /* the window with the overlay */
    overlay_t overlay;
    lv_obj_t *selected;    /* forget_selected runs if the app deletes it. */
    lv_point_t last_click; /* in display pixels */
    bool has_box;
    emp_box_t box_drawn;
    /* The last position of the mouse in a window. mouse_window can be closed: compare only the pointer. */
    emp_window_t *mouse_window; /* NULL: the mouse is outside. */
    float mouse_x;
    float mouse_y;
    bool has_kept_mouse; /* The app did not get the last movement. */
} inspector_t;

static inspector_t inspector;
static emp_inspector_text_t shown_text; /* The labels have pointers to it. */
static emp_inspector_text_t new_text;

/* The colors are fixed, thus the panel is readable in each theme. */
static const emp_style_t full_style = {.name = "inspector", .w = EMP_FULL, .h = EMP_FULL};
static const emp_style_t panel_style = {
    .name = "inspector_panel", .flow = EMP_COLUMN, .gap = 2, .pad = 3, .w = EMP_FIT, .h = EMP_FIT,
    .max_w = EMP_FULL, .max_h = EMP_FULL, .bg = EMP_SLATE_900, .text_color = EMP_SLATE_100, .font = EMP_FONT_SANS,
    .text_size = EMP_TEXT_XS,
};
static const emp_style_t table_style = {.name = "inspector_table", .flow = EMP_ROW, .gap = 3, .w = EMP_FIT, .h = EMP_FIT};
static const emp_style_t names_style = {.name = "inspector_names", .text_color = EMP_SKY_300};
static const emp_style_t sources_style = {.name = "inspector_sources", .text_color = EMP_AMBER_300};

/* --- Selected widget --- */

static void forget_selected(lv_event_t *event)
{
    if (lv_event_get_target_obj(event) == inspector.selected) { /* The event can also come from a child. */
        inspector.selected = NULL;
    }
}

/* NULL selects nothing. */
static void select_widget(lv_obj_t *widget)
{
    if (widget == inspector.selected) {
        return;
    }
    if (inspector.selected != NULL) {
        (void)lv_obj_remove_event_cb(inspector.selected, forget_selected);
        inspector.selected = NULL;
    }
    if (widget != NULL && lv_obj_add_event_cb(widget, forget_selected, LV_EVENT_DELETE, NULL) != NULL) {
        inspector.selected = widget;
    }
}

/* --- Overlay --- */

/* Runs also if the window closes. */
static void forget_overlay(lv_event_t *event)
{
    (void)event;
    inspector.overlay = (overlay_t){0};
    inspector.window = NULL;
    inspector.has_box = false;
    select_widget(NULL);
}

static void draw_box(lv_event_t *event)
{
    if (inspector.has_box) {
        emp_box_draw(lv_event_get_layer(event), &inspector.box_drawn);
    }
}

static void set_box(bool has_box, const emp_box_t *box)
{
    if (has_box == inspector.has_box && (!has_box || emp_box_is_equal(box, &inspector.box_drawn))) {
        return;
    }
    if (inspector.has_box) {
        const lv_area_t old_area = emp_box_drawn_area(&inspector.box_drawn);
        (void)lv_obj_invalidate_area(inspector.overlay.box, &old_area);
    }
    inspector.has_box = has_box;
    if (has_box) {
        inspector.box_drawn = *box;
        const lv_area_t new_area = emp_box_drawn_area(box);
        (void)lv_obj_invalidate_area(inspector.overlay.box, &new_area);
    }
}

static void set_text(lv_obj_t *label, char *shown, const char *text, size_t size)
{
    if (strcmp(shown, text) != 0) {
        (void)memcpy(shown, text, size);
        lv_label_set_text_static(label, shown);
    }
}

/* Puts the panel on the side of the display that does not have the selected widget. */
static void place_panel(void)
{
    const int32_t width = lv_display_get_horizontal_resolution(lv_obj_get_display(inspector.overlay.root));
    const lv_area_t *box = &inspector.box_drawn.areas[EMP_BOX_BORDER];
    const bool is_left = inspector.has_box && box->x1 / 2 + box->x2 / 2 > width / 2;
    const lv_align_t align = is_left ? LV_ALIGN_TOP_LEFT : LV_ALIGN_TOP_RIGHT;
    if (lv_obj_get_style_align(inspector.overlay.panel, LV_PART_MAIN) != align) {
        lv_obj_set_align(inspector.overlay.panel, align);
    }
}

/* The app can move the widget to a different display. */
static void check_selection(void)
{
    if (inspector.selected != NULL &&
        lv_obj_get_display(inspector.selected) != lv_obj_get_display(inspector.overlay.root)) {
        select_widget(NULL);
    }
}

/* LVGL sends this event before each frame of the display. A change of the selected widget always needs a frame. If
 * nothing changed, the function changes nothing, thus an idle app stays idle. */
static void start_frame(lv_event_t *event)
{
    (void)event;
    if (inspector.overlay.root == NULL) {
        return;
    }
    check_selection();
    emp_box_t box = {0};
    if (inspector.selected != NULL) {
        lv_obj_update_layout(inspector.selected); /* LVGL does this after the event. */
    }
    if (inspector.selected != NULL) { /* A callback for the new layout can delete the widget. */
        box = emp_box_of(inspector.selected);
    }
    set_box(inspector.selected != NULL, &box);
    emp_inspector_describe(inspector.selected, &new_text);
    set_text(inspector.overlay.header, shown_text.header, new_text.header, sizeof(new_text.header));
    set_text(inspector.overlay.names, shown_text.names, new_text.names, sizeof(new_text.names));
    set_text(inspector.overlay.values, shown_text.values, new_text.values, sizeof(new_text.values));
    set_text(inspector.overlay.sources, shown_text.sources, new_text.sources, sizeof(new_text.sources));
    place_panel();
}

/* Asks for a frame, thus start_frame runs. */
static void request_update(void)
{
    (void)lv_obj_invalidate(inspector.overlay.panel);
}

/* Makes a widget that does not react to the user and has no style of the LVGL theme. Returns NULL if there is no
 * memory. */
static lv_obj_t *add_widget(lv_obj_t *parent, const emp_style_t *style)
{
    lv_obj_t *widget = parent != NULL ? lv_obj_create(parent) : NULL;
    if (widget == NULL) {
        return NULL;
    }
    lv_obj_remove_style_all(widget);
    lv_obj_set_clickable(widget, false);
    lv_obj_set_scrollbar_mode(widget, LV_SCROLLBAR_MODE_OFF);
    if (emp_style_apply(widget, style) != EMP_OK) {
        lv_obj_delete(widget);
        return NULL;
    }
    return widget;
}

static lv_obj_t *add_label(lv_obj_t *parent, const emp_style_t *style)
{
    lv_obj_t *label = parent != NULL ? lv_label_create(parent) : NULL;
    if (label == NULL) {
        return NULL;
    }
    lv_obj_remove_style_all(label);
    lv_label_set_text_static(label, "");
    return style == NULL || emp_style_apply(label, style) == EMP_OK ? label : NULL;
}

/* The app gets the position of the mouse again. data is the window that had the overlay. NULL has no effect. */
static void return_mouse(void *data)
{
    emp_window_t *window = data;
    if (window == NULL || emp_window_screen(window) == NULL) {
        return; /* NULL screen: the window closed. */
    }
    const bool is_inside = inspector.mouse_window == window;
    (void)emp_window_input(window, &(emp_input_t){
                                       .kind = is_inside ? EMP_INPUT_MOUSE_MOVE : EMP_INPUT_MOUSE_LEAVE,
                                       .x = inspector.mouse_x,
                                       .y = inspector.mouse_y,
                                   });
}

/* Returns the window for return_mouse, or NULL if the app knows the position of the mouse. */
static emp_window_t *close_overlay(void)
{
    if (inspector.overlay.root == NULL) {
        return NULL;
    }
    emp_window_t *window = inspector.has_kept_mouse ? inspector.window : NULL;
    lv_display_t *display = lv_obj_get_display(inspector.overlay.root);
    (void)lv_display_remove_event_cb_with_user_data(display, start_frame, NULL);
    lv_obj_delete(inspector.overlay.root); /* It calls forget_overlay. */
    inspector.has_kept_mouse = false;
    return window;
}

static void open_overlay(emp_window_t *window)
{
    lv_display_t *display = lv_obj_get_display(emp_window_screen(window));
    lv_obj_t *root = add_widget(lv_display_get_layer_sys(display), &full_style);
    if (root == NULL || lv_obj_add_event_cb(root, forget_overlay, LV_EVENT_DELETE, NULL) == NULL) {
        emp_log(EMP_LOG_ERROR, "The inspector cannot open, because there is no memory.");
        if (root != NULL) {
            lv_obj_delete(root);
        }
        return;
    }
    overlay_t *overlay = &inspector.overlay;
    inspector.window = window;
    inspector.has_kept_mouse = false;
    overlay->root = root;
    overlay->box = add_widget(root, &full_style);
    overlay->panel = add_widget(root, &panel_style);
    overlay->header = add_label(overlay->panel, NULL);
    lv_obj_t *table = add_widget(overlay->panel, &table_style);
    overlay->names = add_label(table, &names_style);
    overlay->values = add_label(table, NULL);
    overlay->sources = add_label(table, &sources_style);
    const bool is_complete = overlay->box != NULL && overlay->header != NULL && overlay->names != NULL &&
                             overlay->values != NULL && overlay->sources != NULL;
    if (!is_complete || lv_obj_add_event_cb(overlay->box, draw_box, LV_EVENT_DRAW_MAIN, NULL) == NULL ||
        lv_display_add_event_cb(display, start_frame, LV_EVENT_REFR_START, NULL) == NULL) {
        emp_log(EMP_LOG_ERROR, "The inspector cannot open, because there is no memory.");
        (void)close_overlay(); /* A new overlay did not keep a movement. */
        return;
    }
    (void)memset(&shown_text, 0, sizeof(shown_text));
}

/* --- Selection --- */

static bool contains(const lv_obj_t *widget, lv_point_t point)
{
    lv_area_t area;
    lv_obj_get_coords(widget, &area);
    return point.x >= area.x1 && point.x <= area.x2 && point.y >= area.y1 && point.y <= area.y2;
}

/* Returns the visible child that the user sees at this position, or NULL. */
static lv_obj_t *child_at(const lv_obj_t *parent, lv_point_t point)
{
    for (uint32_t i = lv_obj_get_child_count(parent); i > 0U; i--) {
        lv_obj_t *child = lv_obj_get_child(parent, (int32_t)i - 1);
        if (child != inspector.overlay.root && !lv_obj_is_hidden(child) && contains(child, point)) {
            return child;
        }
    }
    return NULL;
}

/* LVGL finds only the widgets that react to a click. The inspector also needs the others. */
static lv_obj_t *widget_at(lv_display_t *display, lv_point_t point)
{
    lv_obj_t *const layers[] = {
        lv_display_get_layer_sys(display),
        lv_display_get_layer_top(display),
    };
    lv_obj_t *widget = NULL;
    for (size_t i = 0; i < sizeof(layers) / sizeof(layers[0]) && widget == NULL; i++) {
        widget = child_at(layers[i], point);
    }
    if (widget == NULL) {
        widget = lv_display_get_screen_active(display);
    }
    lv_obj_t *child = widget != NULL ? child_at(widget, point) : NULL;
    while (child != NULL) {
        widget = child;
        child = child_at(widget, point);
    }
    return widget;
}

/* Returns the parent, or NULL for a screen and for a widget on a layer of LVGL. */
static lv_obj_t *selectable_parent(lv_obj_t *widget)
{
    lv_obj_t *parent = lv_obj_get_parent(widget);
    const bool is_layer = parent != NULL && lv_obj_get_parent(parent) == NULL &&
                          parent != lv_display_get_screen_active(lv_obj_get_display(widget));
    return is_layer ? NULL : parent;
}

/* Returns true if the widget is the parent, a child of it, or a child of a child. */
static bool is_in(const lv_obj_t *widget, const lv_obj_t *parent)
{
    while (widget != NULL && widget != parent) {
        widget = lv_obj_get_parent(widget);
    }
    return widget != NULL;
}

/* Returns the parent of a text if the keyboard can reach the parent, for example a button. If not, returns the widget. A
 * container is also clickable in LVGL, thus only the focus group shows that the text is a part of a control. */
static lv_obj_t *owner_of(lv_obj_t *widget)
{
    lv_obj_t *parent = lv_obj_get_parent(widget);
    const bool is_part = parent != NULL && lv_obj_check_type(widget, &lv_label_class) &&
                         lv_obj_get_group(widget) == NULL && lv_obj_get_group(parent) != NULL;
    return is_part ? parent : widget;
}

/* A click on the same place selects the parent, but a mouse can move a little between two clicks. */
static bool is_same_place(lv_point_t first, lv_point_t second)
{
    const int32_t limit = 4;
    return LV_ABS(first.x - second.x) <= limit && LV_ABS(first.y - second.y) <= limit;
}

static void select_at(lv_point_t point)
{
    if (contains(inspector.overlay.panel, point)) {
        return;
    }
    check_selection();
    lv_obj_t *widget = widget_at(lv_obj_get_display(inspector.overlay.root), point);
    lv_obj_t *next = widget != NULL ? owner_of(widget) : NULL;
    if (inspector.selected != NULL && is_same_place(point, inspector.last_click) && is_in(widget, inspector.selected)) {
        lv_obj_t *parent = selectable_parent(inspector.selected);
        next = parent != NULL ? parent : widget; /* The selection starts again at the widget, also at a text. */
    }
    inspector.last_click = point;
    select_widget(next);
    lv_obj_scroll_to_y(inspector.overlay.panel, 0, LV_ANIM_OFF);
    request_update();
}

/* --- Input --- */

static lv_point_t to_point(float x, float y)
{
    return (lv_point_t){.x = emp_input_coordinate(x), .y = emp_input_coordinate(y)};
}

static void toggle(emp_window_t *window)
{
    const bool was_here = inspector.window == window;
    return_mouse(close_overlay());
    if (!was_here) {
        open_overlay(window);
    }
}

static void remember_mouse(emp_window_t *window, const emp_input_t *input)
{
    if (input->kind == EMP_INPUT_MOUSE_MOVE) {
        inspector.mouse_window = window;
        inspector.mouse_x = input->x;
        inspector.mouse_y = input->y;
    } else if (input->kind == EMP_INPUT_MOUSE_LEAVE && inspector.mouse_window == window) {
        inspector.mouse_window = NULL;
    }
}

/* The events of the window with the overlay. Returns true if the app does not get the event. */
static bool handle_input(emp_window_t *window, const emp_input_t *input)
{
    switch (input->kind) {
    case EMP_INPUT_MOUSE_MOVE:
    case EMP_INPUT_MOUSE_LEAVE:
        inspector.has_kept_mouse = true;
        return true;
    case EMP_INPUT_MOUSE_BUTTON:
        if (inspector.mouse_window == window) {
            select_at(to_point(inspector.mouse_x, inspector.mouse_y));
        }
        return true;
    case EMP_INPUT_TOUCH:
        select_at(to_point(input->x, input->y));
        return true;
    case EMP_INPUT_MOUSE_WHEEL: {
        const int32_t line_height = lv_font_get_line_height(lv_obj_get_style_text_font(inspector.overlay.panel, 0));
        lv_obj_scroll_by_bounded(inspector.overlay.panel, 0, (int32_t)(input->y * 3.0f * (float)line_height),
                                 LV_ANIM_OFF);
        return true;
    }
    default:
        request_update(); /* A key can change the state of the widget without a new image. */
        return false;
    }
}

static bool filter_input(emp_window_t *window, const emp_input_t *input)
{
    remember_mouse(window, input);
    if (input->kind == EMP_INPUT_KEY && input->key == inspector.key) {
        if (!input->repeated) {
            toggle(window);
        }
        return true;
    }
    return inspector.overlay.root != NULL && inspector.window == window && handle_input(window, input);
}

/* --- Start and stop --- */

lv_obj_t *emp_inspector_selected(void)
{
    return inspector.selected;
}

bool emp_inspector_is_open(const lv_display_t *display)
{
    return inspector.overlay.root != NULL && lv_obj_get_display(inspector.overlay.root) == display;
}

void emp_inspector_set_hidden(bool hidden)
{
    if (inspector.overlay.root != NULL) {
        lv_obj_set_hidden(inspector.overlay.root, hidden);
    }
}

emp_result_t emp_inspector_start(uint32_t key)
{
    const emp_result_t result = emp_check_ui_call();
    if (result == EMP_OK) {
        inspector.key = key != 0U ? key : (uint32_t)EMP_KEY_F12;
        inspector.mouse_window = NULL; /* An old position is not correct any more. */
        emp_platform_set_input_filter(filter_input);
    }
    return result;
}

emp_result_t emp_inspector_stop(void)
{
    const emp_result_t result = emp_check_ui_call();
    if (result == EMP_OK) {
        emp_platform_set_input_filter(NULL);
        emp_window_t *window = close_overlay();
        if (window != NULL) {
            /* The caller can be a callback of a widget. LVGL 9.6.1 crashes if a device gets a new event while it handles
             * one, thus the event waits. If the queue is full, the app gets the next movement. */
            (void)emp_post(return_mouse, window);
        }
    }
    return result;
}
