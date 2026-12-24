#include <emp_internal/core.h>
#include <emp_internal/log.h>
#include <emp_internal/system.h>

#include <stddef.h>

enum {
    DISPLAYS_MAX = 32, /* The windows of Empennage and the displays that the app makes with LVGL. */
    LVGL_DPI_AT_SCALE_1 = 160 /* LV_DPX returns its argument at this DPI. */
};

typedef struct display_scale {
    const lv_display_t *display; /* NULL: this place is free. */
    float scale;
} display_scale_t;

static display_scale_t scales[DISPLAYS_MAX];
static bool reduced_motion;
static uint32_t frame_period;

/* Returns the place of the display. For NULL, it returns a free place. Returns NULL if there is none. */
static display_scale_t *find_place(const lv_display_t *display)
{
    for (size_t i = 0; i < DISPLAYS_MAX; i++) {
        if (scales[i].display == display) {
            return &scales[i];
        }
    }
    return NULL;
}

static void forget_display(lv_event_t *event)
{
    display_scale_t *place = lv_event_get_user_data(event);
    place->display = NULL;
}

emp_result_t emp_display_set_scale(lv_display_t *display, float scale)
{
    if (display == NULL || !(scale >= 0.5f && scale <= 8.0f)) {
        emp_log(EMP_LOG_ERROR, "A display scale must be between 0.5 and 8.");
        return EMP_ERROR_INVALID_ARGUMENT;
    }
    const bool changed = emp_display_scale(display) != scale;
    display_scale_t *place = find_place(display);
    if (place != NULL && !changed) {
        return EMP_OK;
    }
    if (place == NULL) {
        place = find_place(NULL);
        if (place == NULL) {
            return EMP_ERROR_LIMIT_REACHED;
        }
        if (lv_display_add_event_cb(display, forget_display, LV_EVENT_DELETE, place) == NULL) {
            return EMP_ERROR_OUT_OF_MEMORY;
        }
        place->display = display;
    }
    place->scale = scale;
    lv_display_set_dpi(display, (int32_t)((float)LVGL_DPI_AT_SCALE_1 * scale + 0.5f));
    if (changed) {
        (void)lv_display_send_event(display, LV_EVENT_RESOLUTION_CHANGED, NULL);
    }
    return EMP_OK;
}

float emp_display_scale(const lv_display_t *display)
{
    const bool is_valid = emp_check_ui_call() == EMP_OK && display != NULL;
    const display_scale_t *place = is_valid ? find_place(display) : NULL;
    return place != NULL ? place->scale : 1.0f;
}

void emp_system_set_reduced_motion(bool reduced)
{
    reduced_motion = reduced;
}

bool emp_system_reduced_motion(void)
{
    return reduced_motion;
}

void emp_system_set_frame_period(uint32_t milliseconds)
{
    frame_period = milliseconds;
}

uint32_t emp_system_frame_period(void)
{
    return frame_period;
}
