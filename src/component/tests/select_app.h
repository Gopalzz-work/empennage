/* An app with a select, for the tests of the select. */

#ifndef SELECT_APP_H
#define SELECT_APP_H

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* With EMP_SIZE_MD and a display scale of 1, in pixels */
enum {
    SELECT_HEIGHT = 36,
    SELECT_ROW_HEIGHT = 33,
    SELECT_FRAME = 10, /* the borders and the padding of the open list */
    SELECT_ROWS_MAX = 10
};

typedef struct select_app {
    uint32_t changes; /* calls of on_change */
    uint32_t index;   /* the index of the last call */
    bool was_open;    /* The list was open in the last call. */
} select_app_t;

extern const char *const select_cities[]; /* 14 texts */
enum { SELECT_CITY_COUNT = 14 };

/* Counts the call. The user data is a select_app_t. */
void select_app_change(lv_obj_t *select, uint32_t index, void *user_data);

/* Makes a select with the name "City" and the cities. It is 200 pixels wide. */
lv_obj_t *select_app_add(lv_obj_t *parent, select_app_t *app, uint32_t selected);

/* Returns the panel of the open list of the selected window, or NULL. */
lv_obj_t *select_app_list(void);

/* The widget that scrolls. Its children are the row widgets. */
lv_obj_t *select_app_body(void);

/* Returns the row with this text, or NULL if no row shows it. */
lv_obj_t *select_app_row(const char *text);

/* Returns true if the ring is at the item with this text, and the item is visible completely. */
bool select_app_active(const char *text);

/* Returns true if only the item with this text has the check mark. NULL: no visible item has it. */
bool select_app_marked(const char *text);

/* Draws the UI, then clicks the row with this text. */
void select_app_click(const char *text);

/* Presses and releases a key. */
void select_app_key(uint32_t key);

/* Types characters. */
void select_app_type(const char *text);

#endif
