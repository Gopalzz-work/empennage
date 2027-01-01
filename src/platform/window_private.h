/* The data of a window. Only the sources of the platform module use it. */

#ifndef EMP_WINDOW_PRIVATE_H
#define EMP_WINDOW_PRIVATE_H

#include <emp_internal/input.h>
#include <emp_internal/utf8.h>
#include <empennage/display.h>
#include <empennage/window.h>
#include <lvgl.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { EMP_FINGERS_MAX = 10 };

/* The mouse and the first finger are one pointer, because LVGL uses only one position. */
typedef struct emp_pointer {
    lv_indev_t *device;
    lv_point_t position;
    bool pressed;
    bool has_finger; /* A finger uses the pointer, and the mouse has no effect. */
    uint64_t finger;
    uint64_t other_fingers[EMP_FINGERS_MAX]; /* These fingers have no effect until they leave the screen. */
    uint32_t other_finger_count;
    float wheel_rest_x; /* The part of a display pixel that did not scroll yet */
    float wheel_rest_y;
} emp_pointer_t;

/* A widget that gets a key after the widget with the focus */
typedef struct emp_fallback {
    lv_obj_t *widget; /* NULL: none. */
    uint32_t changes; /* counts the changes of widget */
} emp_fallback_t;

typedef struct emp_keyboard {
    lv_indev_t *device;
    lv_group_t *own_group;   /* The window makes it and deletes it. */
    lv_group_t *focus_group; /* receives the keys. Usually it is own_group. */
    uint32_t key;            /* The key that the device reports to LVGL */
    bool pressed;
    bool enter_pressed;
    lv_obj_t *enter_widget; /* The widget that received the Enter key. NULL after LVGL deleted it. */
    emp_fallback_t cancel; /* receives LV_EVENT_CANCEL after Escape */
    emp_fallback_t enter;  /* receives LV_EVENT_KEY after Enter */
} emp_keyboard_t;

struct SDL_Window;
struct emp_wayland_image;

/* The last size of a window that was not maximized, in logical pixels. A window of the system keeps it when the scale
 * changes. */
typedef struct emp_floating_size {
    float width;
    float height;
    float scale; /* The scale of the window at that time */
} emp_floating_size_t;

struct emp_window {
    lv_display_t *display; /* NULL: this place is free. */
    struct SDL_Window *system_window; /* NULL in windowless mode */
    struct emp_wayland_image *wayland_image; /* The shared memory of the last image. NULL: SDL3 shows the images. */
    int32_t windowless_x; /* the position in windowless mode, because no system keeps it */
    int32_t windowless_y;
    bool key_repeats;                 /* The last event of the system was a key that the user holds. Its text is next. */
    bool show_failed;                 /* The window did not show the last image of the software renderer. */
    bool closing;          /* The window closes when the current event ends. */
    emp_present_mode_t present_mode;
    int32_t min_width;  /* logical pixels. 0: no limit */
    int32_t min_height; /* logical pixels. 0: no limit */
    emp_floating_size_t floating;
    uint32_t frame_period; /* milliseconds. 0: the period of LVGL */
    emp_subpixel_t pixel_order; /* the order that the system reports. EMP_SUBPIXEL_OFF: grayscale text */
    bool (*on_close)(emp_window_t *window, void *user_data);
    void *user_data;
    emp_pointer_t pointer;
    emp_keyboard_t keyboard;
};

/* The content of a window in display pixels, and the facts about its monitor */
typedef struct emp_window_size {
    int32_t width;
    int32_t height;
    float scale;
    uint32_t frame_period; /* milliseconds between two frames. 0: the period of LVGL */
    emp_subpixel_t pixel_order; /* EMP_SUBPIXEL_RGB, EMP_SUBPIXEL_BGR or EMP_SUBPIXEL_OFF */
} emp_window_size_t;

/* The part of the platform module that depends on the window system. Windowless mode is one of them. */
typedef struct emp_window_system {
    emp_result_t (*start)(void);
    void (*stop)(void);

    /* Makes the window of the system. The description has no values 0 for the size. Writes the real size, which can be
     * different. The display does not exist yet. */
    emp_result_t (*open)(emp_window_t *window, const emp_window_desc_t *desc, emp_window_size_t *size);
    void (*close)(emp_window_t *window);

    /* Changes the size in logical pixels. The new size comes to emp_window_resized. */
    emp_result_t (*set_size)(emp_window_t *window, int32_t width, int32_t height);
    emp_result_t (*set_title)(emp_window_t *window, const char *title);

    /* The position of the content in the units of the desktop. EMP_ERROR_NOT_SUPPORTED: the system has no positions. */
    emp_result_t (*set_position)(emp_window_t *window, int32_t x, int32_t y);
    emp_result_t (*get_position)(const emp_window_t *window, int32_t *x, int32_t *y);

    /* Waits for an event, but not longer than max_wait_ms or until the next LVGL timer. Then handles all events. */
    emp_result_t (*handle_events)(uint32_t max_wait_ms);

    /* Ends the wait of handle_events, or the next wait if there is none now. Each thread can call it. This is the only
     * way to wake the event loop from a different thread. */
    void (*wake)(void);

    /* Puts text on the clipboard. The text is valid UTF-8. An empty text empties the clipboard. */
    emp_result_t (*set_clipboard)(const char *text);

    /* Copies the text of the clipboard with emp_copy_clipboard_text. Without a text, the result is an empty text. */
    emp_result_t (*read_clipboard)(char *buffer, size_t size, size_t *length);

    /* Draws the changes at the end of a step. NULL: the refresh timer of LVGL draws them. */
    void (*draw)(void);

    /* The renderer shows its image in a window of the system. */
    bool visible;
} emp_window_system_t;

/* The window system of windowless mode, in emp_windowless.c */
extern const emp_window_system_t emp_windowless_system;

/* The windows of the operating system, in emp_sdl_window.c */
extern const emp_window_system_t emp_sdl_window_system;

/* The full image of a display in LV_COLOR_FORMAT_XRGB8888, without padding between the rows */
typedef struct emp_software_image {
    const uint8_t *pixels;
    int32_t width;
    int32_t height;
} emp_software_image_t;

typedef enum emp_show_result {
    EMP_SHOW_DONE,
    EMP_SHOW_WAITS, /* The system still reads the older images. The window calls emp_software_show_again later. */
    EMP_SHOW_FAILED /* SDL_GetError has the reason. */
} emp_show_result_t;

/* The rows of an image that wait for something. If there are none, first > last. */
typedef struct emp_rows {
    int32_t first;
    int32_t last;
} emp_rows_t;

static inline void emp_rows_clear(emp_rows_t *rows)
{
    *rows = (emp_rows_t){.first = INT32_MAX, .last = -1};
}

/* Adds all rows from first to last, and the rows between them and the other ones. */
static inline void emp_rows_add(emp_rows_t *rows, int32_t first, int32_t last)
{
    rows->first = first < rows->first ? first : rows->first;
    rows->last = last > rows->last ? last : rows->last;
}

/* Shows a part of an image in a window of the operating system: all rows from first_row to last_row. Returns false if the
 * rows must wait for emp_software_show_again. The log contains an error, and the rows then do not wait. */
bool emp_sdl_show_rows(emp_window_t *window, const emp_software_image_t *image, int32_t first_row, int32_t last_row);

/* Shows the rows that wait, in emp_software_driver.c. Without such rows it does nothing. */
void emp_software_show_again(const emp_window_t *window);

/* The images of a Wayland window in shared memory, in emp_wayland_image.c.
 * The first emp_wayland_start after a start of SDL3 asks the compositor. It returns false if SDL3 must show the images. The
 * log then has one warning. */
bool emp_wayland_start(void);

/* Call it before SDL3 stops. No image exists. */
void emp_wayland_stop(void);

/* As emp_sdl_show_rows. It allocates memory only for the first image and for a new size. */
emp_show_result_t emp_wayland_show_rows(emp_window_t *window, const emp_software_image_t *source, int32_t first_row,
                                        int32_t last_row);

/* Deletes the shared memory of a window. Without an image it does nothing. */
void emp_wayland_delete_image(emp_window_t *window);

/* The monitor of a window, in emp_sdl_monitor.c.
 * emp_sdl_valid_scale returns the scale, or 1 if the system does not know it. */
float emp_sdl_valid_scale(float scale);
float emp_sdl_window_scale(struct SDL_Window *system_window);

/* SDL3 has its own unit of length for windows. On Windows and X11 it is a display pixel, and on Wayland it is a logical
 * pixel. Returns the number of these units for one logical pixel. */
float emp_sdl_window_units(struct SDL_Window *system_window);

/* Gives the window its minimum size for the current scale. Returns false after an error of SDL3. */
bool emp_sdl_set_min_size(const emp_window_t *window);

/* Call it when the size, the position or the monitor of the window can be different. If the scale changed, the display
 * gets the new scale, and the system gets a new size: the size in logical pixels stays the same. */
void emp_sdl_follow_scale(emp_window_t *window);

/* Returns the time between two frames of the monitor in milliseconds. */
uint32_t emp_sdl_frame_period(struct SDL_Window *system_window);

/* Asks the system for the pixel order of the monitor, in emp_sdl_pixel_order.c. Returns EMP_SUBPIXEL_OFF if the order is not
 * known, if the monitor is turned, or if the user turned off font smoothing or subpixel text. */
emp_subpixel_t emp_sdl_pixel_order(struct SDL_Window *system_window);

/* Ends the drag of a title bar or an edge, in emp_sdl_drag.c. The event functions of SDL3 then return. */
void emp_sdl_end_drag(struct SDL_Window *system_window);

/* The clipboard of the operating system, in emp_sdl_clipboard.c. The comments are in emp_window_system_t. */
emp_result_t emp_sdl_set_clipboard(const char *text);
emp_result_t emp_sdl_read_clipboard(char *buffer, size_t size, size_t *length);

/* Returns the active window system. Returns NULL if the platform module does not run or has no window system. */
const emp_window_system_t *emp_platform_window_system(void);

/* Returns subpixel_text of emp_config_t. */
emp_subpixel_t emp_platform_subpixel_text(void);

/* Returns true if the current step must end soon: the app called emp_quit in emp_run, emp_stop or emp_window_close. */
bool emp_platform_step_must_end(void);

/* Returns true for an open window, and also if it closes when the current event ends. */
bool emp_window_is_open(const emp_window_t *window);

/* Returns true if a minimum of one window is open. */
bool emp_windows_any_open(void);

/* Changes a length in logical pixels to display pixels. The result is a minimum of 1. */
int32_t emp_to_display_pixels(int32_t length, float scale);

/* Sets the size of the display in display pixels. A minimized window has the size 0: the display then does not change.
 * Returns EMP_ERROR_INVALID_ARGUMENT if the size is too large. */
emp_result_t emp_window_resized(emp_window_t *window, int32_t width, int32_t height);

/* Sets the time between two frames of a window. 0 has no effect. All animations of the app run with the shortest period of
 * the open windows, because LVGL has one timer for them. */
void emp_window_set_frame_period(emp_window_t *window, uint32_t milliseconds);

/* Sets the pixel order that the system reports. If this changes the text, the function marks the full display as changed.
 * Returns EMP_ERROR_INVALID_ARGUMENT for EMP_SUBPIXEL_AUTO. */
emp_result_t emp_window_set_pixel_order(emp_window_t *window, emp_subpixel_t order);

/* Widgets run callbacks between these two calls. A window that the app closes in a callback stays until the last
 * emp_windows_end_callbacks. */
void emp_windows_begin_callbacks(void);
void emp_windows_end_callbacks(void);

/* Returns true between these two calls. */
bool emp_windows_run_callbacks(void);

/* Use it in place of emp_windows_end_callbacks in a function that SDL3 calls. SDL3 then still uses its window and its
 * event queue, thus the closed windows and a stop wait for the next emp_windows_end_callbacks. */
void emp_windows_leave_callbacks(void);

/* If callbacks run now, the last emp_windows_end_callbacks calls stop, and the result is true. */
bool emp_windows_stop_later(void (*stop)(void));

/* Returns true if a closed window or a stop waits for emp_windows_end_callbacks. */
bool emp_windows_end_waits(void);

/* Asks the system if the user wants less motion. Returns false if the system has no such setting. SDL3 must run. */
bool emp_read_reduced_motion(void);

/* Closes all windows immediately. */
void emp_windows_close_all(void);

/* Copies a text as emp_clipboard_text describes it: without invalid bytes, and with a line feed for each line end. The
 * text can come from a different program. */
emp_result_t emp_copy_clipboard_text(const char *text, char *buffer, size_t size, size_t *length);

/* Makes and deletes the input devices and the focus group of a window. The display exists during both calls. */
emp_result_t emp_window_input_start(emp_window_t *window);
void emp_window_input_stop(emp_window_t *window);

/* The keys of the window go to this group. The comment of emp_display_set_focus_group describes the focus. */
void emp_window_use_focus_group(emp_window_t *window, lv_group_t *group);

#endif
