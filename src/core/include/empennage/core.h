/* Error codes, configuration, and start and stop of Empennage. */

#ifndef EMPENNAGE_CORE_H
#define EMPENNAGE_CORE_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Only the UI thread can call the functions of Empennage and LVGL. The UI thread is the thread that called
 * emp_start. The comment of a function names each exception. */

typedef enum emp_result {
    EMP_OK = 0,
    EMP_ERROR_ALREADY_STARTED,
    EMP_ERROR_NOT_STARTED,
    EMP_ERROR_OUT_OF_MEMORY,
    EMP_ERROR_NOT_SUPPORTED,    /* This version, this build or this system does not have the function. */
    EMP_ERROR_INVALID_ARGUMENT, /* The log contains the reason. */
    EMP_ERROR_WRONG_THREAD,     /* The caller is not the UI thread. */
    EMP_ERROR_LIMIT_REACHED,    /* The value or the number of objects is above a fixed limit. See limits.h. */
    EMP_ERROR_QUEUE_FULL,       /* The UI thread did not handle the messages in time. */
    EMP_ERROR_FILE,             /* The file does not exist, or the system cannot read it. */
    EMP_ERROR_BAD_FORMAT,       /* The content of a file is damaged or has the wrong format. */
    EMP_ERROR_SYSTEM,           /* The operating system or SDL3 returned an error. The log contains its text. */
    EMP_ERROR_NO_VULKAN,        /* No GPU with Vulkan 1.3 is available. */
    EMP_ERROR_GPU,              /* A Vulkan function returned an error. The log contains its name. */
    EMP_ERROR_GPU_LOST          /* The GPU driver reset, and the renderer could not continue. */
} emp_result_t;

/* The CMake options EMP_RENDERER_VULKAN and EMP_RENDERER_SOFTWARE can leave out one renderer. EMP_RENDERER_AUTO is then the other
 * one, without a fallback. If the app selects the missing one, emp_start returns EMP_ERROR_NOT_SUPPORTED. */
typedef enum emp_renderer {
    /* Vulkan with a GPU. If it is not available, the software renderer and a warning in the log. If Vulkan starts, but it
     * cannot show images in the first window, emp_window_open changes to the software renderer. */
    EMP_RENDERER_AUTO = 0,
    EMP_RENDERER_VULKAN,   /* Vulkan with a GPU. If it is not available, emp_start returns an error. A Vulkan driver that draws
                            * with the CPU is not a GPU, thus a slow fallback is never hidden. */
    EMP_RENDERER_SOFTWARE  /* The software renderer of LVGL, for a small app: on Windows, a window with one button uses 8 MB of
                            * memory, and 100 MB with Vulkan. Large windows and motion need more CPU time. */
} emp_renderer_t;

/* The order of the red, green and blue parts of a pixel. Subpixel text needs it. Turned text, text in a widget with an
 * opacity, a rotation or a scale, and all text of the software renderer are always grayscale. */
typedef enum emp_subpixel {
    EMP_SUBPIXEL_AUTO = 0, /* The order and the font settings that the system reports. If the system does not report them, for
                            * example on Wayland, the text is grayscale. */
    EMP_SUBPIXEL_OFF,      /* All text is grayscale. */
    EMP_SUBPIXEL_RGB,      /* The app knows the order, for example from its own settings. The system has no effect. */
    EMP_SUBPIXEL_BGR
} emp_subpixel_t;

typedef struct emp_config {
    emp_renderer_t renderer;
    emp_subpixel_t subpixel_text;
    bool vulkan_validation; /* Use the Vulkan validation layers. The log contains their messages as errors. */
    /* A file that keeps the Vulkan pipelines for the next start. NULL: no file. The path is UTF-8, and its folder must exist.
     * emp_stop writes the file. It also replaces a damaged file and one from a different driver. If it cannot write the
     * file, the log has a warning. The software renderer does not use the file. See docs/renderers.md. */
    const char *pipeline_cache_file;
} emp_config_t;

/* Starts LVGL and all modules of Empennage. Call it before each other emp_ or lv_ function, but emp_log_set can be
 * first. NULL is the default configuration, with all values 0.
 * Returns EMP_ERROR_ALREADY_STARTED if Empennage or LVGL runs already. After an error, nothing runs. */
emp_result_t emp_start(const emp_config_t *config);

/* Handles the messages that emp_post accepted, closes all windows, and stops Empennage and LVGL. This deletes all
 * widgets. The app can then start Empennage again.
 *
 * In a callback of a widget or a timer, in a message handler and in on_close, emp_stop returns EMP_OK, but the stop starts
 * later: the event loop first completes its current step, and more callbacks can run in this step. Until the stop starts:
 * - all widgets and windows are valid
 * - emp_post accepts messages, and the stop handles them
 * - emp_window_open returns EMP_ERROR_NOT_STARTED, and emp_start returns EMP_ERROR_ALREADY_STARTED
 * - one more emp_stop returns EMP_OK and has no effect. This is also true while the stop runs.
 * After the stop, emp_run returns EMP_OK. The app must then start Empennage again before it uses Empennage or LVGL.
 *
 * Do not call emp_stop in a callback that the app causes itself outside of the event loop, for example with
 * lv_obj_send_event or lv_timer_handler in main. The stop then starts immediately, and LVGL still uses the widget.
 *
 * Returns EMP_ERROR_NOT_STARTED if Empennage does not run. */
emp_result_t emp_stop(void);

/* Returns a short English text for the log, for example "out of memory". Each thread can call it. */
const char *emp_result_text(emp_result_t result);

/* Returns the reason why the last create function of a component returned NULL. On a different thread than the UI thread, it returns
 * EMP_ERROR_WRONG_THREAD. */
emp_result_t emp_last_error(void);

#ifdef __cplusplus
}
#endif

#endif
