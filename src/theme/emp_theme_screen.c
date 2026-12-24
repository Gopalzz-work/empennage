/* The background and the text color of each window. An LVGL theme gives them to each object without a parent. */

#include "theme_private.h"

#include <emp_internal/style.h>
#include <emp_internal/theme.h>
#include <empennage/tokens.h>

/* The screens use this LVGL style, and not a style of Empennage. Thus lv_obj_remove_style_all and an LVGL theme of the
 * app remove it completely, and a style of the app is always stronger. */
static lv_style_t screen_style;
static lv_theme_t *screen_theme;

/* LVGL calls it for each new object, after the theme that the display had before. */
static void apply_theme(lv_theme_t *theme, lv_obj_t *object)
{
    (void)theme;
    if (lv_obj_get_parent(object) == NULL) {
        lv_obj_add_style(object, &screen_style, LV_PART_MAIN);
    }
}

emp_result_t emp_theme_screen_start(void)
{
    screen_theme = lv_theme_create();
    if (screen_theme == NULL) {
        return EMP_ERROR_OUT_OF_MEMORY;
    }
    lv_style_init(&screen_style);
    return EMP_OK;
}

void emp_theme_screen_stop(void)
{
    lv_theme_delete(screen_theme);
    screen_theme = NULL;
    lv_style_reset(&screen_style);
}

emp_result_t emp_theme_screen_set(const emp_color_tokens_t *colors)
{
    lv_color32_t background = {0};
    lv_color32_t text = {0};
    emp_result_t result = emp_color_value(colors->background, &background);
    if (result == EMP_OK) {
        result = emp_color_value(colors->foreground, &text);
    }
    if (result == EMP_OK) {
        lv_style_set_bg_color(&screen_style, lv_color_make(background.red, background.green, background.blue));
        lv_style_set_bg_opa(&screen_style, background.alpha);
        lv_style_set_text_color(&screen_style, lv_color_make(text.red, text.green, text.blue));
        lv_style_set_text_opa(&screen_style, text.alpha);
    }
    return result;
}

void emp_theme_setup_display(lv_display_t *display)
{
    lv_theme_t *parent = lv_display_get_theme(display);
    if (parent != NULL) {
        lv_theme_copy(screen_theme, parent); /* Widgets read the fonts and the colors of the LVGL theme. */
    }
    lv_theme_set_parent(screen_theme, parent);
    lv_theme_set_apply_cb(screen_theme, apply_theme);
    lv_display_set_theme(display, screen_theme);
    /* LVGL made this screen together with the display, thus it has only the old theme. */
    lv_theme_apply(lv_display_get_screen_active(display));
}
