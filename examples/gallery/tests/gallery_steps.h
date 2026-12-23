/* Steps that the tests of the gallery share. */

#ifndef GALLERY_STEPS_H
#define GALLERY_STEPS_H

#include "gallery.h"

#include <empennage/testkit.h>

/* Starts the test app with the gallery in a window of this size. */
void start_gallery(gallery_t *gallery, int32_t width, int32_t height);

/* Presses a key and draws the result. */
void press(uint32_t key, uint32_t modifiers);

/* Returns the widget that gets the keys, or NULL. */
lv_obj_t *focused_widget(const gallery_t *gallery);

/* Returns true if the widget is a child of parent, on any level. */
bool is_inside(const lv_obj_t *widget, const lv_obj_t *parent);

/* Presses Tab until the widget has the focus. */
void tab_to(const gallery_t *gallery, const lv_obj_t *widget);

#endif
