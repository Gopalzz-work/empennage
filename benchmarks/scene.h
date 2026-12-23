/* The scene of the benchmark: a page with cards. There are two versions with the same widgets and the same look: one with
 * Empennage, and one with plain LVGL. The test benchmark_scene compares them. */

#ifndef BENCHMARK_SCENE_H
#define BENCHMARK_SCENE_H

#include <empennage/core.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>

/* The cards fill a window of 1920 x 1080 logical pixels exactly. The rows below them are visible after a scroll. */
enum {
    SCENE_WIDTH = 1920,
    SCENE_HEIGHT = 1080,
    SCENE_COLUMNS = 12,
    SCENE_VISIBLE_ROWS = 8,
    SCENE_ROWS = 12,
    SCENE_CARDS = SCENE_COLUMNS * SCENE_ROWS,
    SCENE_BUTTONS_IN_CARD = 2,
    SCENE_BUTTONS = SCENE_CARDS * SCENE_BUTTONS_IN_CARD,
    SCENE_VISIBLE_BUTTONS = SCENE_COLUMNS * SCENE_VISIBLE_ROWS * SCENE_BUTTONS_IN_CARD,
    SCENE_WIDGETS_IN_CARD = 12,
    SCENE_VISIBLE_WIDGETS = SCENE_COLUMNS * SCENE_VISIBLE_ROWS * SCENE_WIDGETS_IN_CARD + 1 /* with the page */
};

typedef struct scene {
    lv_obj_t *page; /* It scrolls. */
    lv_obj_t *buttons[SCENE_BUTTONS]; /* in the order of the cards */
} scene_t;

/* The texts of one card */
typedef struct card_text {
    char title[16];
    char value[16];
    const char *badge;
    const char *caption;
} card_text_t;

void scene_card_text(size_t index, card_text_t *text);

/* One version of the scene. Call the functions between emp_start and emp_stop. */
typedef struct scene_ui {
    const char *key;  /* for the result file */
    const char *name; /* for the report */
    /* Prepares the styles. The window is open, but it has no widgets. The theme is light. */
    emp_result_t (*start)(lv_display_t *display);
    void (*stop)(void); /* Releases the styles. No widget exists. */
    emp_result_t (*create)(lv_obj_t *screen, scene_t *scene);
    emp_result_t (*set_dark)(bool dark);
    lv_obj_t *(*create_button)(lv_obj_t *parent, const char *text); /* NULL after an error */
} scene_ui_t;

extern const scene_ui_t scene_empennage;
extern const scene_ui_t scene_lvgl;

#endif
