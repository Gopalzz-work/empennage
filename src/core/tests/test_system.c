/* The platform writes the display scale and the motion setting, and other modules read them. */

#include <emp_internal/system.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

static unsigned int event_count;

static void count_event(lv_event_t *event)
{
    (void)event;
    event_count++;
}

static void check_scale(void)
{
    lv_display_t *first = lv_display_create(300, 200);
    lv_display_t *second = lv_display_create(300, 200);
    emp_check(emp_display_scale(first) == 1.0f, "the first scale of a display is 1");

    emp_check(lv_display_add_event_cb(first, count_event, LV_EVENT_RESOLUTION_CHANGED, NULL) != NULL,
              "the display accepts an event function");
    emp_check(emp_display_set_scale(first, 1.5f) == EMP_OK, "a display accepts a scale");
    emp_check(emp_display_scale(first) == 1.5f, "the display keeps the scale");
    emp_check(emp_display_scale(second) == 1.0f, "each display has its own scale");
    emp_check(event_count == 1U, "the display reports the change");
    emp_check(LV_DPX_CALC(lv_display_get_dpi(first), 100) == 150, "LVGL uses the same scale");

    emp_check(emp_display_set_scale(first, 1.5f) == EMP_OK && event_count == 1U, "an equal scale is not a change");
    emp_check(emp_display_set_scale(first, 0.0f) == EMP_ERROR_INVALID_ARGUMENT, "a scale of 0 is an error");
    emp_check(emp_display_set_scale(NULL, 1.0f) == EMP_ERROR_INVALID_ARGUMENT, "a missing display is an error");
    emp_check(emp_display_scale(first) == 1.5f, "an error does not change the scale");

    lv_display_delete(second);
    lv_display_delete(first);
}

/* LVGL starts a display with LV_DPI_DEF, which is not the DPI of scale 1. */
static void check_first_scale(void)
{
    lv_display_t *display = lv_display_create(300, 200);
    event_count = 0;
    emp_check(lv_display_add_event_cb(display, count_event, LV_EVENT_RESOLUTION_CHANGED, NULL) != NULL,
              "the display accepts an event function");
    emp_check(emp_display_set_scale(display, 1.0f) == EMP_OK, "a display accepts the scale 1");
    emp_check(LV_DPX_CALC(lv_display_get_dpi(display), 100) == 100, "LVGL uses the scale 1");
    emp_check(event_count == 0U, "the first scale 1 is not a change");

    lv_display_set_dpi(display, 200);
    emp_check(emp_display_set_scale(display, 1.0f) == EMP_OK, "a display accepts an equal scale");
    emp_check(lv_display_get_dpi(display) == 200 && event_count == 0U, "a repeated equal scale changes nothing");

    emp_check(emp_display_set_scale(display, 2.0f) == EMP_OK, "a display accepts a different scale");
    emp_check(LV_DPX_CALC(lv_display_get_dpi(display), 100) == 200, "LVGL uses the scale 2");
    emp_check(event_count == 1U, "a different scale is a change");
    lv_display_delete(display);
}

static void check_many_displays(void)
{
    bool all_accepted = true;
    for (int i = 0; i < EMP_WINDOWS_MAX * 2; i++) {
        lv_display_t *display = lv_display_create(300, 200);
        all_accepted = all_accepted && emp_display_set_scale(display, 2.0f) == EMP_OK;
        lv_display_delete(display);
    }
    emp_check(all_accepted, "a deleted display gives its place to a new display");
}

int main(void)
{
    emp_check(!emp_system_reduced_motion(), "without information, the system has full motion");
    emp_check(emp_start(NULL) == EMP_OK, "the start succeeds");
    check_scale();
    check_first_scale();
    check_many_displays();

    emp_check(emp_version() == EMP_VERSION && EMP_VERSION >= EMP_VERSION_NUMBER(0, 1, 0),
              "the library and the headers have the same version");
    /* The platform module wrote the setting of this computer. */
    emp_system_set_reduced_motion(false);
    emp_check(!emp_system_reduced_motion(), "the motion setting can change");
    emp_system_set_reduced_motion(true);
    emp_check(emp_system_reduced_motion(), "the motion setting stays available");
    emp_check(emp_system_frame_period() == 0U, "without a window, the time between two frames is not known");
    emp_system_set_frame_period(7);
    emp_check(emp_system_frame_period() == 7U, "the time between two frames stays available");
    emp_check(emp_stop() == EMP_OK, "the stop succeeds");
    emp_check(!emp_system_reduced_motion() && emp_system_frame_period() == 0U, "the facts end with the app");
    return emp_check_exit_code();
}
