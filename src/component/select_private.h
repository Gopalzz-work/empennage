/* The parts of the select: emp_select.c has the component, emp_select_list.c has the open list, and emp_select_search.c
 * finds an item by its first letters. */

#ifndef EMP_SELECT_PRIVATE_H
#define EMP_SELECT_PRIVATE_H

#include "component_private.h"

#include <empennage/select.h>

enum {
    EMP_SELECT_ROWS_MAX = 10,                       /* rows of the open list that are visible completely */
    EMP_SELECT_SLOT_COUNT = EMP_SELECT_ROWS_MAX + 2, /* The first and the last row can be visible in part. */
    EMP_SELECT_SEARCH_MAX = 32                      /* characters */
};

/* The letters that the user typed */
typedef struct emp_select_search {
    uint32_t characters[EMP_SELECT_SEARCH_MAX]; /* Unicode numbers of small letters */
    uint32_t length;
    uint32_t time; /* the time of the last letter, from the clock of LVGL */
} emp_select_search_t;

/* The data of a select. A slot is one row widget of the open list. It shows a different item after a scroll. */
typedef struct emp_select {
    emp_component_t component; /* always the first member */
    lv_obj_t *widget;          /* NULL while LVGL deletes it */
    lv_obj_t *arrow;           /* NULL after the app deletes it */
    const char **items;        /* They point into texts. */
    char *texts;               /* one block with the texts of all items */
    char *placeholder;         /* never NULL */
    uint32_t item_count;
    uint32_t selected; /* EMP_NO_INDEX: none */
    emp_size_t size;
    bool has_muted_label; /* The label has the style of the placeholder. */
    void (*on_change)(lv_obj_t *select, uint32_t index, void *user_data);

    lv_obj_t *overlay; /* NULL: the list is closed. The other members of the list are then not valid. */
    lv_area_t place;   /* the position of the list in the window */
    int32_t row_height; /* display pixels */
    uint32_t active;    /* the item that the keys move from */
    uint32_t pressed;   /* the item of the last press. The widget can get a different item before the release. */
    uint32_t slot_items[EMP_SELECT_SLOT_COUNT]; /* EMP_NO_INDEX: the widget is hidden. */
    emp_select_search_t search;
} emp_select_t;

/* --- emp_select.c --- */

/* The user chose an item: closes the list, and calls the app if the item is new. The app can delete the select, thus this
 * is the last step of the caller. */
void emp_select_choose(const emp_select_t *select, uint32_t index);

/* --- emp_select_list.c --- */

/* Opens the list, if there are items and it is not open. A callback of the app for the focus can delete the select, thus
 * this is the last step of the caller. */
void emp_select_open(emp_select_t *select);

/* Closes the list if it is open. The focus returns, thus this is the last step also. */
void emp_select_close(const emp_select_t *select);

/* The selected item changed. */
void emp_select_show_selected(emp_select_t *select);

/* --- emp_select_search.c --- */

/* Adds a typed character to the search. Returns the item to go to, or EMP_NO_INDEX if no item matches or if the key is not
 * a character. */
uint32_t emp_select_find(emp_select_t *select, uint32_t key);

#endif
