/* The scene with plain LVGL. It uses LVGL as its documentation recommends:
 * - All widgets with the same look share their styles. No widget has a local style.
 * - The scene has its own look, thus it turns off the theme of LVGL. LVGL then adds no other styles to the widgets.
 * - A new theme changes the shared styles, and then LVGL updates all widgets one time.
 * The fonts come from the text module of Empennage, because the two scenes must draw the same glyphs. */

#include "scene.h"

#include <emp_internal/text.h>
#include <empennage/component.h>
#include <empennage/display.h>

#include <math.h>
#include <stdint.h>

typedef enum style_id {
    STYLE_PAGE,
    STYLE_CARD,
    STYLE_ROW,
    STYLE_BADGE,
    STYLE_TITLE,
    STYLE_VALUE,
    STYLE_CAPTION,
    STYLE_SMALL_TEXT,
    STYLE_BUTTON,
    STYLE_BUTTON_FOCUS,
    STYLE_PRIMARY,
    STYLE_PRIMARY_HOVER,
    STYLE_PRIMARY_PRESSED,
    STYLE_PRIMARY_DISABLED,
    STYLE_SECONDARY,
    STYLE_SECONDARY_HOVER,
    STYLE_SECONDARY_PRESSED,
    STYLE_SECONDARY_DISABLED,
    STYLE_COUNT
} style_id_t;

typedef struct colors {
    uint32_t background;
    uint32_t card;
    uint32_t text;
    uint32_t muted_text;
    uint32_t border;
    uint32_t primary;
    uint32_t primary_text;
    uint32_t secondary;
    uint32_t secondary_text;
} colors_t;

static const colors_t light = {
    .background = 0xFFFFFF, .card = 0xFFFFFF, .text = 0x09090B, .muted_text = 0x52525C, .border = 0xE4E4E7,
    .primary = 0x155DFC, .primary_text = 0xFFFFFF, .secondary = 0xE4E4E7, .secondary_text = 0x18181B,
};
static const colors_t dark = {
    .background = 0x09090B, .card = 0x18181B, .text = 0xFAFAFA, .muted_text = 0x9F9FA9, .border = 0x3F3F46,
    .primary = 0x2B7FFF, .primary_text = 0x09090B, .secondary = 0x27272A, .secondary_text = 0xFAFAFA,
};

static lv_style_t styles[STYLE_COUNT];
static lv_style_transition_dsc_t color_change;
static float scale;

static int32_t pixels(float logical_pixels)
{
    return (int32_t)lroundf(logical_pixels * scale);
}

static lv_opa_t opacity(uint32_t percent)
{
    return (lv_opa_t)((percent * 255U + 50U) / 100U);
}

/* --- Styles --- */

static void set_background(style_id_t id, uint32_t color)
{
    lv_style_set_bg_color(&styles[id], lv_color_hex(color));
    lv_style_set_bg_opa(&styles[id], LV_OPA_COVER);
}

/* The colors of a button in all states. hover is the part of the text color in percent for the hover state,
 * and the pressed state has two times this part. */
static void set_button_colors(style_id_t first, const colors_t *colors, uint32_t area, uint32_t text, uint32_t hover)
{
    const lv_color_t mix = lv_color_hex(colors->text);
    const lv_color_t color = lv_color_hex(area);
    set_background(first, area);
    lv_style_set_text_color(&styles[first], lv_color_hex(text));
    lv_style_set_bg_color(&styles[first + 1], lv_color_mix(mix, color, opacity(hover)));
    lv_style_set_bg_color(&styles[first + 2], lv_color_mix(mix, color, opacity(2U * hover)));
    lv_style_set_bg_color(&styles[first + 3], color);
}

static void set_colors(const colors_t *colors)
{
    set_background(STYLE_PAGE, colors->background);
    set_background(STYLE_CARD, colors->card);
    lv_style_set_text_color(&styles[STYLE_CARD], lv_color_hex(colors->text));
    lv_style_set_border_color(&styles[STYLE_CARD], lv_color_hex(colors->border));
    set_background(STYLE_BADGE, colors->secondary);
    lv_style_set_text_color(&styles[STYLE_BADGE], lv_color_hex(colors->secondary_text));
    lv_style_set_text_color(&styles[STYLE_CAPTION], lv_color_hex(colors->muted_text));
    lv_style_set_outline_color(&styles[STYLE_BUTTON_FOCUS], lv_color_hex(colors->primary));
    set_button_colors(STYLE_PRIMARY, colors, colors->primary, colors->primary_text, 15);
    set_button_colors(STYLE_SECONDARY, colors, colors->secondary, colors->secondary_text, 10);
    lv_style_set_text_opa(&styles[STYLE_SECONDARY_DISABLED], LV_OPA_50);
}

static void set_flex(style_id_t id, lv_flex_flow_t flow, lv_flex_align_t main, lv_flex_align_t cross)
{
    lv_style_set_layout(&styles[id], LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(&styles[id], flow);
    lv_style_set_flex_main_place(&styles[id], main);
    lv_style_set_flex_cross_place(&styles[id], cross);
    lv_style_set_flex_track_place(&styles[id], cross); /* for the free space across the one line of a row */
}

static emp_result_t set_font(style_id_t id, uint32_t weight, float size)
{
    const lv_font_t *font = NULL;
    const emp_result_t result = emp_text_font("Inter", weight, pixels(size), &font);
    if (result == EMP_OK) {
        lv_style_set_text_font(&styles[id], font);
    }
    return result;
}

static void set_boxes(void)
{
    set_flex(STYLE_PAGE, LV_FLEX_FLOW_ROW_WRAP, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_style_set_pad_all(&styles[STYLE_PAGE], pixels(16));
    lv_style_set_pad_gap(&styles[STYLE_PAGE], pixels(8));
    lv_style_set_size(&styles[STYLE_PAGE], LV_PCT(100), LV_PCT(100));

    set_flex(STYLE_CARD, LV_FLEX_FLOW_COLUMN, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_START);
    lv_style_set_pad_all(&styles[STYLE_CARD], pixels(8));
    lv_style_set_size(&styles[STYLE_CARD], pixels(150), pixels(126));
    lv_style_set_border_width(&styles[STYLE_CARD], LV_MAX(pixels(1), 1));
    lv_style_set_radius(&styles[STYLE_CARD], pixels(8));
    lv_style_set_shadow_width(&styles[STYLE_CARD], pixels(3) * 2);
    lv_style_set_shadow_offset_y(&styles[STYLE_CARD], pixels(1));
    lv_style_set_shadow_color(&styles[STYLE_CARD], lv_color_black());
    lv_style_set_shadow_opa(&styles[STYLE_CARD], opacity(10));

    set_flex(STYLE_ROW, LV_FLEX_FLOW_ROW, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER);
    lv_style_set_size(&styles[STYLE_ROW], LV_PCT(100), LV_SIZE_CONTENT);

    set_flex(STYLE_BADGE, LV_FLEX_FLOW_ROW, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_style_set_pad_hor(&styles[STYLE_BADGE], pixels(8));
    lv_style_set_size(&styles[STYLE_BADGE], LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_style_set_radius(&styles[STYLE_BADGE], LV_RADIUS_CIRCLE);
}

static void set_buttons(void)
{
    static const lv_style_prop_t properties[] = {LV_STYLE_BG_COLOR, LV_STYLE_BG_OPA, LV_STYLE_TEXT_OPA,
                                                 LV_STYLE_PROP_INV};
    lv_style_transition_dsc_init(&color_change, properties, lv_anim_path_ease_in_out, 150, 0, NULL);
    set_flex(STYLE_BUTTON, LV_FLEX_FLOW_ROW, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_style_set_size(&styles[STYLE_BUTTON], LV_SIZE_CONTENT, pixels(32));
    lv_style_set_min_width(&styles[STYLE_BUTTON], pixels(32));
    lv_style_set_pad_hor(&styles[STYLE_BUTTON], pixels(12));
    lv_style_set_pad_gap(&styles[STYLE_BUTTON], pixels(8));
    lv_style_set_radius(&styles[STYLE_BUTTON], pixels(6));
    lv_style_set_transition(&styles[STYLE_BUTTON], &color_change);
    lv_style_set_outline_width(&styles[STYLE_BUTTON_FOCUS], pixels(2));
    lv_style_set_outline_pad(&styles[STYLE_BUTTON_FOCUS], pixels(2));
    lv_style_set_bg_opa(&styles[STYLE_PRIMARY_DISABLED], LV_OPA_50);
    lv_style_set_bg_opa(&styles[STYLE_SECONDARY_DISABLED], LV_OPA_50);
}

static emp_result_t start(lv_display_t *display)
{
    scale = emp_display_scale(display);
    lv_display_set_theme(display, NULL);
    for (size_t i = 0; i < STYLE_COUNT; i++) {
        lv_style_init(&styles[i]);
    }
    set_boxes();
    set_buttons();
    set_colors(&light);
    emp_result_t result = set_font(STYLE_TITLE, 500, 14);
    if (result == EMP_OK) {
        result = set_font(STYLE_VALUE, 600, 18);
    }
    if (result == EMP_OK) {
        result = set_font(STYLE_SMALL_TEXT, 400, 12);
    }
    return result == EMP_OK ? set_font(STYLE_BUTTON, 500, 14) : result;
}

static void stop(void)
{
    for (size_t i = 0; i < STYLE_COUNT; i++) {
        lv_style_reset(&styles[i]);
    }
}

/* --- Widgets --- */

static lv_obj_t *add_box(lv_obj_t *parent, style_id_t id)
{
    lv_obj_t *box = lv_obj_create(parent);
    if (box != NULL) {
        lv_obj_set_scrollable(box, false);
        lv_obj_set_clickable(box, false);
        lv_obj_add_style(box, &styles[id], LV_PART_MAIN);
    }
    return box;
}

static lv_obj_t *add_label(lv_obj_t *parent, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    if (label != NULL) {
        lv_label_set_text(label, text);
    }
    return label;
}

static bool add_styled_label(lv_obj_t *parent, const char *text, style_id_t id)
{
    lv_obj_t *label = add_label(parent, text);
    if (label != NULL) {
        lv_obj_add_style(label, &styles[id], LV_PART_MAIN);
    }
    return label != NULL;
}

/* first is the style of the default state. The styles of the other states come after it. */
static lv_obj_t *add_button(lv_obj_t *parent, const char *text, style_id_t first)
{
    lv_obj_t *button = lv_button_create(parent);
    if (button == NULL) {
        return NULL;
    }
    lv_obj_add_style(button, &styles[STYLE_BUTTON], LV_PART_MAIN);
    lv_obj_add_style(button, &styles[STYLE_BUTTON_FOCUS], LV_STATE_FOCUS_KEY);
    lv_obj_add_style(button, &styles[first], LV_PART_MAIN);
    lv_obj_add_style(button, &styles[first + 1], LV_STATE_HOVERED);
    lv_obj_add_style(button, &styles[first + 2], LV_STATE_PRESSED);
    lv_obj_add_style(button, &styles[first + 3], LV_STATE_DISABLED);
    return add_label(button, text) != NULL && emp_focus_join(button) == EMP_OK ? button : NULL;
}

static bool add_card(lv_obj_t *page, size_t index, scene_t *scene)
{
    card_text_t text;
    scene_card_text(index, &text);
    lv_obj_t *card = add_box(page, STYLE_CARD);
    lv_obj_t *header = card != NULL ? add_box(card, STYLE_ROW) : NULL;
    if (header == NULL || !add_styled_label(header, text.title, STYLE_TITLE)) {
        return false;
    }
    lv_obj_t *badge = add_box(header, STYLE_BADGE);
    if (badge == NULL || !add_styled_label(badge, text.badge, STYLE_SMALL_TEXT) ||
        !add_styled_label(card, text.value, STYLE_VALUE)) {
        return false;
    }
    lv_obj_t *caption = add_label(card, text.caption);
    lv_obj_t *actions = caption != NULL ? add_box(card, STYLE_ROW) : NULL;
    if (actions == NULL) {
        return false;
    }
    lv_obj_add_style(caption, &styles[STYLE_SMALL_TEXT], LV_PART_MAIN);
    lv_obj_add_style(caption, &styles[STYLE_CAPTION], LV_PART_MAIN);
    lv_obj_t **buttons = &scene->buttons[index * SCENE_BUTTONS_IN_CARD];
    buttons[0] = add_button(actions, "Open", STYLE_PRIMARY);
    buttons[1] = add_button(actions, "Edit", STYLE_SECONDARY);
    return buttons[0] != NULL && buttons[1] != NULL;
}

static emp_result_t create(lv_obj_t *screen, scene_t *scene)
{
    scene->page = add_box(screen, STYLE_PAGE);
    if (scene->page == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_obj_set_scrollable(scene->page, true);
    for (size_t i = 0; i < SCENE_CARDS; i++) {
        if (!add_card(scene->page, i, scene)) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
    }
    return EMP_OK;
}

static emp_result_t set_dark(bool is_dark)
{
    set_colors(is_dark ? &dark : &light);
    lv_obj_report_style_change(NULL);
    return EMP_OK;
}

static lv_obj_t *create_button(lv_obj_t *parent, const char *text)
{
    return add_button(parent, text, STYLE_PRIMARY);
}

const scene_ui_t scene_lvgl = {
    .key = "lvgl",
    .name = "Plain LVGL",
    .start = start,
    .stop = stop,
    .create = create,
    .set_dark = set_dark,
    .create_button = create_button,
};
