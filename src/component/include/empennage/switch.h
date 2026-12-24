/* The switch component. */

#ifndef EMPENNAGE_SWITCH_H
#define EMPENNAGE_SWITCH_H

#include <empennage/component.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct emp_switch_desc {
    const char *text; /* the text beside the switch. NULL: none */
    emp_size_t size;
    bool on;
    bool disabled;

    /* The user changed the value with the mouse, touch or Space. */
    void (*on_change)(lv_obj_t *switch_object, bool on, void *user_data);

    const emp_style_t *style;          /* for the row with the track and the text */
    const emp_style_t *track_style;    /* for the track, on or off */
    const emp_style_t *on_track_style; /* for the track while the switch is on. It is stronger than track_style. */
    const emp_style_t *knob_style;
    const char *accessible_name;
    void *user_data;
} emp_switch_desc_t;

/* Makes a switch. component.h has the rules for all create functions. The track and the knob show the hover, pressed and
 * disabled states of the switch. */
lv_obj_t *emp_switch_create(lv_obj_t *parent, const emp_switch_desc_t *desc);

/* Changes the value. */
emp_result_t emp_switch_set_on(lv_obj_t *switch_object, bool on);

/* Returns the value. */
bool emp_switch_is_on(const lv_obj_t *switch_object);

#ifdef __cplusplus
}
#endif

#endif
