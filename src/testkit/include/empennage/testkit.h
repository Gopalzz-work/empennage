/* Tools for tests of Empennage and of apps: a windowless app, input, frames and golden images. */

#ifndef EMPENNAGE_TESTKIT_H
#define EMPENNAGE_TESTKIT_H

#include <empennage/component.h>
#include <empennage/core.h>
#include <empennage/key.h>
#include <empennage/window.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* --- Checks --- */

/* Records a check. A check that is not true prints its description. */
void emp_check(bool passed, const char *description);

/* Reports that this computer cannot run the test, for example because its GPU has no dual-source blending. CTest then
 * shows the test as skipped, but only if no check failed. It prints the reason. */
void emp_check_skip(const char *reason);

/* Returns the exit code for main: 0 if there was a minimum of one check and all checks passed. */
int emp_check_exit_code(void);

/* --- The windowless app --- */

typedef struct emp_test_desc {
    /* If config.renderer is EMP_RENDERER_AUTO, the environment variable EMP_TEST_RENDERER selects the renderer:
     * "software" or "vulkan". Without the variable, it is the software renderer. Thus the same test runs on both. */
    emp_config_t config;
    int32_t width;  /* logical pixels. 0: 800 */
    int32_t height; /* logical pixels. 0: 600 */
    float scale;    /* the display scale. 0: 1 */
    bool reduced_motion; /* The system asks for less motion. */
} emp_test_desc_t;

/* Calls emp_start without SDL video, opens one window that is not visible, and starts a fake clock. NULL is a
 * description with all values 0. The Vulkan validation layers are always on, and each of their messages is a failed
 * check. In a debug build, a draw task that the Vulkan renderer cannot draw is also a failed check. */
emp_result_t emp_test_start(const emp_test_desc_t *desc);

/* Calls emp_stop. */
emp_result_t emp_test_stop(void);

/* Returns the active screen of the selected window, which is the parent of the first widgets. */
lv_obj_t *emp_test_screen(void);

/* Selects the window for the functions below. A test opens more windows with emp_window_open. NULL selects the window of
 * emp_test_start, which is also the selection at the start. */
emp_result_t emp_test_select_window(emp_window_t *window);

/* Changes the size in logical pixels, as if the user changed the window. */
emp_result_t emp_test_resize(int32_t width, int32_t height);

/* Changes the display scale, as if the user moved the window to a different monitor. The logical size stays the same. */
emp_result_t emp_test_set_scale(float scale);

/* Moves the fake clock by this time, in frames of 10 ms or less. Each frame handles the input, the timers and the
 * messages, and draws the changes. The time moves only here. 0 draws the changes without a time step.
 * If a callback calls emp_stop, the function ends after this frame and returns EMP_OK. The next call returns
 * EMP_ERROR_NOT_STARTED. */
emp_result_t emp_test_run(uint32_t milliseconds);

/* --- Widgets --- */

/* Returns the widget with this role and this name in root. root is a part of the search, and it can be emp_test_screen()
 * or, for a dialog or an open list, lv_display_get_layer_top(lv_obj_get_display(emp_test_screen())).
 * The name is that of emp_accessibility_name, for example the text of a label or a button. It must be equal: a part of
 * the text does not match. A hidden widget also matches.
 * If no widget or more than one matches, the function returns NULL, and the log lists the candidates: the widgets that
 * match, or else the widgets with the same role or the same name. */
lv_obj_t *emp_test_find(lv_obj_t *root, emp_role_t role, const char *name);

/* --- Input. Each function handles its event before it returns. Positions are logical pixels in the window. --- */

/* Moves the mouse. */
emp_result_t emp_test_mouse_move(float x, float y);

/* Presses or releases the left button at the position of the mouse. */
emp_result_t emp_test_mouse_button(bool pressed);

/* Turns the mouse wheel. A positive number of steps scrolls up. */
emp_result_t emp_test_mouse_wheel(float steps);

/* Moves the mouse to the center of the widget, then presses and releases the button. */
emp_result_t emp_test_click(lv_obj_t *widget);

/* A finger touches, moves (pressed is true again) or leaves the screen. Each finger has its own number. */
emp_result_t emp_test_touch(uint32_t finger, bool pressed, float x, float y);

/* Presses and releases a key with the rules of a real window. key is a value of lv_key_t or emp_key_t, or the character on
 * the key, and modifiers are flags of emp_modifier_t. LV_KEY_PREV is Shift+Tab, and EMP_KEY_COPY is Ctrl+C, the same as
 * 'c' with EMP_MODIFIER_CONTROL.
 * Returns EMP_ERROR_NOT_SUPPORTED for a key that a window ignores, and the log names the key. This is each character
 * without a command, for example 's', also with EMP_MODIFIER_CONTROL. To type a character, use emp_test_text. */
emp_result_t emp_test_key(uint32_t key, uint32_t modifiers);

/* Types UTF-8 text. Space is a character: " ". */
emp_result_t emp_test_text(const char *text);

/* Holds the key of a character, for example " ". The widget gets the character one time from the press, and then
 * repeats more times from the held key. emp_key_is_repeated is true for these. */
emp_result_t emp_test_hold_text(const char *character, uint32_t repeats);

/* --- Results. For the geometry of a widget, use the lv_obj_get functions. --- */

/* Draws the UI and compares it with the golden image of this name and of the active renderer. It records one check. A
 * failure saves the actual image and a difference image. Each golden image belongs to one test. */
void emp_check_image(const char *name);

/* Returns the number of frames that the renderer drew since emp_test_start. An idle app draws none. */
uint32_t emp_test_frame_count(void);

/* Returns the number of memory allocations of the UI thread. Compare two values to check a steady frame. */
uint64_t emp_test_allocation_count(void);

/* As emp_test_allocation_count, but only the allocations of Empennage code, without those of LVGL. In a steady frame
 * that draws, LVGL allocates memory for its draw tasks, and Empennage allocates nothing. */
uint64_t emp_test_own_allocation_count(void);

/* Acts as if the GPU driver had reset, and marks all windows as changed. The next frame finds the reset, and the renderer then
 * makes its objects again. Thus call emp_test_run(20) or more before you look at the image.
 * Returns EMP_ERROR_NOT_SUPPORTED on the software renderer. */
emp_result_t emp_test_reset_gpu(void);

#ifdef __cplusplus
}
#endif

#endif
