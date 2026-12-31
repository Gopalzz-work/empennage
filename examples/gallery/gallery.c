#include "gallery.h"
#include "gallery_tools.h"

#include <stdint.h>
#include <stdio.h>

/* --- Styles. In a narrow window, the navigation is a row above the page. From the width md, it is at the left. --- */

/* The LVGL theme gives a screen some space, and EMP_ZERO removes it. */
static const emp_style_t screen_style = {.name = "gallery", .flow = EMP_COLUMN, .pad = EMP_ZERO, .gap = EMP_ZERO};

static const emp_style_t header_style = {
    .name = "gallery header",
    .flow = EMP_ROW, .items = EMP_CENTER, .justify = EMP_BETWEEN, .w = EMP_FULL, .h = EMP_FIT, .pad_x = 4, .pad_y = 3,
    .border = 1, .border_sides = EMP_SIDE_BOTTOM, .border_color = EMP_BORDER,
    .md = {.pad_x = 6},
};

static const emp_style_t body_style = {
    .name = "gallery body",
    .flow = EMP_COLUMN, .w = EMP_FULL, .grow = 1,
    .md = {.flow = EMP_ROW},
};

/* The navigation and the page scroll, and LVGL cuts all that is outside of them. Thus their focus rings are inside. */
static const emp_style_t navigation_style = {
    .name = "gallery navigation",
    .flow = EMP_ROW, .gap = 1, .pad = 2, .w = EMP_FULL, .h = EMP_FIT,
    .border = 1, .border_sides = EMP_SIDE_BOTTOM, .border_color = EMP_BORDER,
    .md = {.flow = EMP_COLUMN, .w = 44, .h = EMP_FULL, .border_sides = EMP_SIDE_RIGHT},
    .lg = {.w = 60, .pad = 4},
    .focus = {.outline = 2, .outline_offset = -2, .outline_color = EMP_RING},
};

static const emp_style_t item_style = {
    .name = "gallery item",
    .flow = EMP_ROW, .items = EMP_CENTER, .w = EMP_FIT, .h = 8, .pad_x = 3, .radius = EMP_RADIUS_MD,
    .bg = EMP_TRANSPARENT, .text_size = EMP_TEXT_SM, .weight = EMP_WEIGHT_MEDIUM, .text_color = EMP_MUTED_FOREGROUND,
    .transition = EMP_TRANSITION_COLORS,
    .md = {.w = EMP_FULL},
    .hover = {.bg = EMP_ACCENT, .bg.mix = 5, .text_color = EMP_ACCENT_FOREGROUND},
    .pressed = {.bg = EMP_ACCENT, .bg.mix = 15, .text_color = EMP_ACCENT_FOREGROUND},
};

/* The selected item has this style after item_style. */
static const emp_style_t selected_style = {
    .name = "gallery item selected",
    .bg = EMP_PRIMARY, .text_color = EMP_PRIMARY_FOREGROUND,
    .hover = {.bg = EMP_PRIMARY, .bg.mix = 15, .text_color = EMP_PRIMARY_FOREGROUND},
    .pressed = {.bg = EMP_PRIMARY, .bg.mix = 30, .text_color = EMP_PRIMARY_FOREGROUND},
};

static const emp_style_t content_style = {
    .name = "gallery content",
    .flow = EMP_COLUMN, .gap = 4, .pad = 4, .w = EMP_FULL, .grow = 1,
    .md = {.h = EMP_FULL, .pad = 6},
    .focus = {.outline = 2, .outline_offset = -2, .outline_color = EMP_RING},
};

static const emp_style_t scrollbar_style = {
    .name = "gallery scrollbar",
    .w = 1.5f, .pad = 0.5f, .radius = EMP_RADIUS_FULL, .bg = EMP_MUTED_FOREGROUND, .bg.opacity = 50,
};

static const emp_style_t full_width = {.w = EMP_FULL};

/* --- Pages --- */

static bool build_page(lv_obj_t *content, const gallery_page_t *page)
{
    return emp_label_create(content, &(emp_label_desc_t){
                                         .text = page->title, .variant = EMP_LABEL_TITLE, .style = &full_width}) != NULL &&
           emp_label_create(content, &(emp_label_desc_t){
                                         .text = page->text, .variant = EMP_LABEL_MUTED, .style = &full_width}) != NULL &&
           page->build(content);
}

/* The page kept the error, or a create function of Empennage returned NULL. */
static emp_result_t page_error(void)
{
    (void)gallery_check(emp_last_error());
    return gallery_take_error();
}

static bool select_item(gallery_t *gallery, size_t index)
{
    lv_obj_t *from = lv_obj_get_child(gallery->navigation, (int32_t)gallery->page);
    lv_obj_t *to = lv_obj_get_child(gallery->navigation, (int32_t)index);
    if (index != gallery->page && !gallery_check(emp_style_remove(from, &selected_style))) {
        return false;
    }
    gallery->page = index;
    lv_obj_scroll_to_view(to, LV_ANIM_OFF);
    return gallery_check(emp_style_apply(to, &selected_style));
}

emp_result_t gallery_open_page(gallery_t *gallery, size_t index)
{
    const gallery_page_t *page = gallery_page_at(index);
    lv_obj_clean(gallery->content);
    lv_obj_scroll_to_y(gallery->content, 0, LV_ANIM_OFF);
    if (select_item(gallery, index) && build_page(gallery->content, page)) {
        return EMP_OK;
    }
    const emp_result_t error = page_error();
    (void)fprintf(stderr, "The page \"%s\" is not complete: %s\n", page->title, emp_result_text(error));
    return error;
}

/* --- Navigation. For the Tab key it is one stop, and the arrow keys select a page. --- */

static void click_item(lv_event_t *event)
{
    const int32_t index = lv_obj_get_index(lv_event_get_current_target_obj(event));
    (void)gallery_open_page(lv_event_get_user_data(event), (size_t)index); /* It reports its errors. */
}

/* An item is not in the Tab order, thus a press gives the focus to the list. */
static void press_item(lv_event_t *event)
{
    lv_group_focus_obj(lv_obj_get_parent(lv_event_get_current_target_obj(event)));
}

static void press_key(lv_event_t *event)
{
    gallery_t *gallery = lv_event_get_user_data(event);
    const size_t last = gallery_page_count() - 1U;
    size_t index = gallery->page;
    switch (lv_event_get_key(event)) {
    case LV_KEY_UP:
    case LV_KEY_LEFT:
        index = index > 0U ? index - 1U : last;
        break;
    case LV_KEY_DOWN:
    case LV_KEY_RIGHT:
        index = index < last ? index + 1U : 0U;
        break;
    case LV_KEY_HOME:
        index = 0;
        break;
    case LV_KEY_END:
        index = last;
        break;
    default:
        break;
    }
    if (index != gallery->page) {
        (void)gallery_open_page(gallery, index); /* It reports its errors. */
    }
}

/* The window has a new size, and the user must see the selected item. LVGL can calculate the layout more than one time
 * before it draws a frame, and only the last one has the correct places. */
static void follow_size(lv_event_t *event)
{
    gallery_t *gallery = lv_event_get_user_data(event);
    const lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_SIZE_CHANGED) {
        gallery->resized = true;
    } else if (code == LV_EVENT_DRAW_MAIN_BEGIN) {
        gallery->resized = false;
    } else if (gallery->resized) {
        lv_obj_scroll_to_view(lv_obj_get_child(gallery->navigation, (int32_t)gallery->page), LV_ANIM_OFF);
    }
}

static bool add_item(gallery_t *gallery, const char *title)
{
    lv_obj_t *item = gallery_add_box(gallery->navigation, &item_style);
    if (item == NULL) {
        return false;
    }
    lv_obj_set_clickable(item, true);
    lv_obj_set_click_focusable(item, false);
    lv_obj_t *label = lv_label_create(item);
    if (label == NULL) {
        return false;
    }
    lv_obj_remove_style_all(label); /* The label then has the text color of the item. */
    lv_label_set_text(label, title);
    return gallery_check(emp_accessibility_set(item, EMP_ROLE_BUTTON, title)) &&
           lv_obj_add_event_cb(item, press_item, LV_EVENT_PRESSED, NULL) != NULL &&
           lv_obj_add_event_cb(item, click_item, LV_EVENT_CLICKED, gallery) != NULL;
}

static bool add_navigation(gallery_t *gallery, lv_obj_t *body)
{
    lv_obj_t *list = gallery_add_box(body, &navigation_style);
    if (list == NULL) {
        return false;
    }
    gallery->navigation = list;
    lv_obj_set_scrollable(list, true);
    lv_obj_set_overflow_visible(list, false); /* The items that are not in the list are not visible. */
    lv_obj_set_clickable(list, true); /* The wheel and a finger also work between two items. */
    lv_obj_set_click_focusable(list, false);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_scroll_with_arrow(list, false); /* The arrow keys select a page. */
    bool added = gallery_check(emp_accessibility_set(list, EMP_ROLE_TABS, "Pages")) &&
                 gallery_check(emp_focus_join(list)) &&
                 lv_obj_add_event_cb(list, press_key, LV_EVENT_KEY, gallery) != NULL &&
                 lv_obj_add_event_cb(list, follow_size, LV_EVENT_SIZE_CHANGED, gallery) != NULL &&
                 lv_obj_add_event_cb(list, follow_size, LV_EVENT_LAYOUT_CHANGED, gallery) != NULL &&
                 lv_obj_add_event_cb(list, follow_size, LV_EVENT_DRAW_MAIN_BEGIN, gallery) != NULL;
    for (size_t i = 0; i < gallery_page_count() && added; i++) {
        added = add_item(gallery, gallery_page_at(i)->title);
    }
    return added;
}

/* --- Theme --- */

/* The widgets stay the same, thus the page keeps its content. */
emp_result_t gallery_set_dark(gallery_t *gallery, bool dark)
{
    const emp_result_t result = emp_theme_set(dark ? &emp_theme_dark : &emp_theme_light);
    return result == EMP_OK ? emp_switch_set_on(gallery->theme_switch, dark) : result;
}

static void change_theme(lv_obj_t *theme_switch, bool on, void *user_data)
{
    if (gallery_set_dark(user_data, on) != EMP_OK) {
        (void)emp_switch_set_on(theme_switch, !on); /* The switch shows the theme that is active. */
    }
}

static bool add_header(gallery_t *gallery, lv_obj_t *screen)
{
    lv_obj_t *header = gallery_add_box(screen, &header_style);
    if (emp_label_create(header, &(emp_label_desc_t){.text = "Empennage", .variant = EMP_LABEL_HEADING}) == NULL) {
        return false;
    }
    gallery->theme_switch =
        emp_switch_create(header, &(emp_switch_desc_t){
                                      .text = "Dark theme", .on_change = change_theme, .user_data = gallery});
    return gallery->theme_switch != NULL;
}

/* --- Create --- */

/* The page has a place in the Tab order: a page without a component can then scroll with the arrow keys. */
static bool add_content(gallery_t *gallery, lv_obj_t *body)
{
    lv_obj_t *content = gallery_add_box(body, &content_style);
    if (content == NULL) {
        return false;
    }
    gallery->content = content;
    lv_obj_set_scrollable(content, true);
    lv_obj_set_overflow_visible(content, false); /* The part of the page that is outside is not visible. */
    lv_obj_set_clickable(content, true); /* The wheel and a finger find only a clickable widget. */
    lv_obj_set_click_focusable(content, false);
    lv_obj_set_scroll_dir(content, LV_DIR_VER);
    return gallery_check(emp_style_apply_part(content, LV_PART_SCROLLBAR, &scrollbar_style)) &&
           gallery_check(emp_focus_join(content));
}

static bool add_body(gallery_t *gallery, lv_obj_t *screen)
{
    lv_obj_t *body = gallery_add_box(screen, &body_style);
    return add_navigation(gallery, body) && add_content(gallery, body);
}

emp_result_t gallery_create(gallery_t *gallery, lv_obj_t *screen)
{
    *gallery = (gallery_t){0};
    const bool created = gallery_check(emp_style_apply(screen, &screen_style)) && add_header(gallery, screen) &&
                         add_body(gallery, screen);
    return created ? gallery_open_page(gallery, 0) : page_error();
}
