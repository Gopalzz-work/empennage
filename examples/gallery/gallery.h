/* The UI of the gallery: a header with the theme switch, a navigation list, and the selected page. */

#ifndef GALLERY_H
#define GALLERY_H

#include <empennage/empennage.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>

/* One page. gallery_pages.inc has the list of all pages, and the navigation and the tests read it. */
typedef struct gallery_page {
    const char *name;  /* for the names of the golden images: a-z, 0-9 and _ */
    const char *title; /* in the navigation and above the page */
    const char *text;  /* what the page shows, and what the user can try */
    bool (*build)(lv_obj_t *page); /* Adds the content to a column. Returns false after an error. */
    bool is_static; /* The page has no component that the keyboard can reach. */
    bool opens; /* Enter on the first component opens something above the UI. The tests then also check this image. */
} gallery_page_t;

size_t gallery_page_count(void);

/* index must be less than gallery_page_count. */
const gallery_page_t *gallery_page_at(size_t index);

/* The app reads the members, but only gallery.c changes them. */
typedef struct gallery {
    lv_obj_t *theme_switch;
    lv_obj_t *navigation; /* Its children are the items, in the order of the pages. */
    lv_obj_t *content;    /* the page. It scrolls. */
    size_t page;          /* the index of the selected page */
    bool resized;         /* The navigation has a new size and is not drawn yet. */
} gallery_t;

/* Builds the UI and opens the first page. gallery must stay valid until LVGL deletes the screen. After an error,
 * the UI is not complete. */
emp_result_t gallery_create(gallery_t *gallery, lv_obj_t *screen);

/* Opens a page. The old page is deleted. */
emp_result_t gallery_open_page(gallery_t *gallery, size_t index);

/* Selects the dark or the light theme. The theme switch shows it. */
emp_result_t gallery_set_dark(gallery_t *gallery, bool dark);

#endif
