/* Windows and the event loop. */

#ifndef EMPENNAGE_WINDOW_H
#define EMPENNAGE_WINDOW_H

#include <empennage/core.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* A window with its own LVGL display. The pointer is valid until the window closes. */
typedef struct emp_window emp_window_t;

typedef enum emp_present_mode {
    EMP_PRESENT_VSYNC = 0, /* Shows each frame at the monitor frequency. */
    EMP_PRESENT_LATEST,    /* Shows the newest frame at the monitor frequency, with less delay. */
    EMP_PRESENT_IMMEDIATE  /* Shows a frame immediately. The image can tear. */
} emp_present_mode_t;

typedef struct emp_window_desc {
    const char *title;       /* NULL: an empty title */
    int32_t width;           /* logical pixels. 0: 800 */
    int32_t height;          /* logical pixels. 0: 600 */
    int32_t min_width;       /* logical pixels. 0: no limit */
    int32_t min_height;      /* logical pixels. 0: no limit */
    bool fixed_size;         /* The user cannot change the size. */
    emp_present_mode_t present_mode; /* If the system does not have the mode, the window uses EMP_PRESENT_VSYNC, and the
                                      * log contains a warning. The software renderer ignores this value. */

    /* The user wants to close the window. Return false to keep it open. NULL: the window closes. */
    bool (*on_close)(emp_window_t *window, void *user_data);
    void *user_data;
} emp_window_desc_t;

/* Opens a window and writes its pointer to window. NULL is a description with all values 0. The function copies the
 * description. Returns EMP_ERROR_LIMIT_REACHED if EMP_WINDOWS_MAX windows are open, and EMP_ERROR_NOT_STARTED after a
 * callback called emp_stop. */
emp_result_t emp_window_open(const emp_window_desc_t *desc, emp_window_t **window);

/* Closes the window and deletes its widgets. It does not call on_close. An app can call it in a callback of a widget
 * in the same window: the window then closes after the callback. If the user drags the window at this time, the drag
 * ends. */
emp_result_t emp_window_close(emp_window_t *window);

/* Returns the active screen, which is the parent of the first widgets. For the LVGL display, use lv_obj_get_display.
 * Returns NULL if the window is not valid, or if the caller is not the UI thread. */
lv_obj_t *emp_window_screen(const emp_window_t *window);

/* Returns the LVGL group that receives the keys of the window now. Tab goes through its widgets in the order of
 * lv_group_add_obj. While a dialog is open, this is the group of the dialog, also for a widget behind the dialog. Thus
 * emp_focus_join in component.h is the usual way to add a plain LVGL widget.
 * Empennage owns the group: do not delete it, do not remove all its widgets at one time, and do not set its focus callback.
 * lv_group_get_focused returns a hidden object of Empennage while no widget has the focus.
 * Returns NULL if the window is not valid, or if the caller is not the UI thread. */
lv_group_t *emp_window_focus_group(const emp_window_t *window);

/* Changes the size in logical pixels. The display then gets LV_EVENT_RESOLUTION_CHANGED. */
emp_result_t emp_window_set_size(emp_window_t *window, int32_t width, int32_t height);

/* Changes the title. The function copies the text. */
emp_result_t emp_window_set_title(emp_window_t *window, const char *title);

/* Runs the event loop until all windows are closed or a callback calls emp_quit or emp_stop. An idle app waits and uses
 * almost no CPU time. Returns an error if the renderer or the system cannot continue.
 *
 * After a reset of the GPU driver, the renderer repairs itself, and the app sees nothing. If 10 tries in approximately 26 s
 * fail, emp_run returns the error one time. The app can then call emp_stop, or call emp_run again: the windows stay open,
 * and after a pause of 10 s the renderer starts a new series of tries. docs/renderers.md describes the rules. */
emp_result_t emp_run(void);

/* Ends emp_run after the current event. The windows stay open until emp_stop. To end emp_run and also close the windows, a
 * callback can call emp_stop: see its comment. */
emp_result_t emp_quit(void);

#ifdef __cplusplus
}
#endif

#endif
