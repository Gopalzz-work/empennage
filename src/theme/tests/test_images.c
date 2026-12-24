/* The same UI in both default themes. Bars take the place of text, because a new font changes each image with text. */

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <stddef.h>

typedef struct box {
    int32_t parent; /* the index of the box that contains this one. -1: the window */
    int32_t x, y, width, height;
    emp_style_t style;
} box_t;

#define AREA(color_name) .style = {.bg = color_name, .radius = EMP_RADIUS_MD}
#define TEXT(color_name) .style = {.bg = color_name, .radius = EMP_RADIUS_XS}

static const box_t boxes[] = {
    /* 0 to 2: text on the window, then less important text */
    {-1, 16, 14, 96, 8, TEXT(EMP_FOREGROUND)},
    {-1, 16, 28, 136, 5, TEXT(EMP_MUTED_FOREGROUND)},
    {-1, 16, 44, 288, 1, .style = {.bg = EMP_BORDER}},
    /* 3 to 8: a card with text and a quiet area */
    {-1, 16, 56, 140, 108, .style = {.bg = EMP_CARD, .border = 1, .border_color = EMP_BORDER, .radius = EMP_RADIUS_LG,
                                     .shadow = EMP_SHADOW_SM}},
    {3, 12, 12, 64, 7, TEXT(EMP_CARD_FOREGROUND)},
    {3, 12, 24, 100, 5, TEXT(EMP_MUTED_FOREGROUND)},
    {3, 12, 40, 114, 54, AREA(EMP_MUTED)},
    {6, 10, 12, 70, 6, TEXT(EMP_FOREGROUND)},
    {6, 10, 26, 90, 5, TEXT(EMP_MUTED_FOREGROUND)},
    /* 9 to 12: an input, and an input with the focus and selected text */
    {-1, 172, 56, 132, 26, .style = {.bg = EMP_BACKGROUND, .border = 1, .border_color = EMP_INPUT,
                                     .radius = EMP_RADIUS_MD}},
    {9, 8, 9, 60, 5, TEXT(EMP_MUTED_FOREGROUND)},
    {-1, 172, 94, 132, 26, .style = {.bg = EMP_BACKGROUND, .border = 1, .border_color = EMP_INPUT,
                                     .radius = EMP_RADIUS_MD, .outline = 2, .outline_offset = 2,
                                     .outline_color = EMP_RING}},
    {11, 6, 5, 70, 14, .style = {.bg = EMP_SELECTION}},
    {12, 4, 4, 60, 6, TEXT(EMP_FOREGROUND)},
    /* 14 to 21: buttons */
    {-1, 16, 180, 64, 26, AREA(EMP_PRIMARY)},
    {14, 14, 10, 36, 6, TEXT(EMP_PRIMARY_FOREGROUND)},
    {-1, 90, 180, 64, 26, AREA(EMP_SECONDARY)},
    {16, 14, 10, 36, 6, TEXT(EMP_SECONDARY_FOREGROUND)},
    {-1, 16, 214, 64, 26, AREA(EMP_DANGER)},
    {18, 14, 10, 36, 6, TEXT(EMP_DANGER_FOREGROUND)},
    {-1, 90, 214, 64, 26, .style = {.bg = EMP_PRIMARY, .radius = EMP_RADIUS_MD, .outline = 2, .outline_offset = 2,
                                    .outline_color = EMP_RING}},
    {20, 14, 10, 36, 6, TEXT(EMP_PRIMARY_FOREGROUND)},
    /* 22 to 27: an open list with the item under the mouse */
    {-1, 172, 134, 132, 106, .style = {.bg = EMP_POPOVER, .border = 1, .border_color = EMP_BORDER,
                                       .radius = EMP_RADIUS_LG, .shadow = EMP_SHADOW_LG}},
    {22, 14, 14, 60, 6, TEXT(EMP_POPOVER_FOREGROUND)},
    {22, 5, 30, 120, 26, AREA(EMP_ACCENT)},
    {24, 9, 10, 74, 6, TEXT(EMP_ACCENT_FOREGROUND)},
    {22, 14, 66, 50, 6, TEXT(EMP_POPOVER_FOREGROUND)},
    {22, 14, 86, 84, 5, TEXT(EMP_MUTED_FOREGROUND)},
    /* 28 to 30: the layer behind a dialog, and the dialog */
    {-1, 0, 256, 320, 64, .style = {.bg = EMP_OVERLAY}},
    {28, 70, 12, 180, 40, .style = {.bg = EMP_POPOVER, .border = 1, .border_color = EMP_BORDER,
                                    .radius = EMP_RADIUS_LG, .shadow = EMP_SHADOW_XL}},
    {29, 14, 16, 90, 6, TEXT(EMP_POPOVER_FOREGROUND)},
};

enum { BOX_COUNT = sizeof(boxes) / sizeof(boxes[0]) };

static void add_boxes(void)
{
    static const emp_style_t window = {.bg = EMP_BACKGROUND};
    lv_obj_t *widgets[BOX_COUNT];
    lv_obj_t *screen = emp_test_screen();
    lv_obj_remove_style_all(screen);
    emp_check(emp_style_apply(screen, &window) == EMP_OK, "the window accepts the style");
    for (size_t i = 0; i < BOX_COUNT; i++) {
        const box_t *box = &boxes[i];
        widgets[i] = lv_obj_create(box->parent < 0 ? screen : widgets[box->parent]);
        lv_obj_remove_style_all(widgets[i]);
        lv_obj_set_scrollable(widgets[i], false);
        lv_obj_set_pos(widgets[i], box->x, box->y);
        lv_obj_set_size(widgets[i], box->width, box->height);
        emp_check(emp_style_apply(widgets[i], &box->style) == EMP_OK, "the box accepts the style");
    }
}

int main(void)
{
    emp_check(emp_test_start(&(emp_test_desc_t){.width = 320, .height = 320}) == EMP_OK, "the test app starts");
    add_boxes();
    emp_check_image("theme_light");
    emp_check(emp_theme_set(&emp_theme_dark) == EMP_OK, "the app changes to the dark theme");
    emp_check_image("theme_dark");
    emp_check(emp_theme_set(&emp_theme_light) == EMP_OK, "the app changes back to the light theme");
    emp_check_image("theme_light");

    /* Without its color, the ring needs no space around the widget. It must have the space again after the change. */
    static const emp_theme_t clear_ring = {.tokens.color.ring = EMP_TRANSPARENT};
    emp_check(emp_theme_set(&clear_ring) == EMP_OK && emp_test_run(20) == EMP_OK, "the app shows no ring");
    emp_check(emp_theme_set(&emp_theme_light) == EMP_OK, "the app shows the ring again");
    emp_check_image("theme_light");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
