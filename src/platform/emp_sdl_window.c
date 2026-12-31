/* The windows and the events of the operating system, through SDL3. */

#include "focus_private.h"
#include "post_private.h"
#include "window_private.h"

#include <emp_internal/input.h>
#include <emp_internal/log.h>
#include <emp_internal/platform.h>
#include <empennage/key.h>

#include <SDL3/SDL.h>

#include <stddef.h>

enum { EVENTS_PER_STEP_MAX = 1000 }; /* The other events wait for the next step. Thus the window always shows changes. */

/* The name of the SDL3 property that connects a window of the system to its emp_window_t */
static const char window_property[] = "empennage.window";

/* The type of the event that only wakes the event loop */
static Uint32 wake_event;

static emp_result_t system_error(const char *action)
{
    emp_log(EMP_LOG_ERROR, "SDL3 could not %s: %s", action, SDL_GetError());
    return EMP_ERROR_SYSTEM;
}

static emp_window_t *window_of(SDL_Window *system_window)
{
    return SDL_GetPointerProperty(SDL_GetWindowProperties(system_window), window_property, NULL);
}

/* --- Events --- */

static uint32_t to_modifiers(SDL_Keymod state)
{
    return ((state & SDL_KMOD_SHIFT) != 0U ? (uint32_t)EMP_MODIFIER_SHIFT : 0U) |
           ((state & SDL_KMOD_CTRL) != 0U ? (uint32_t)EMP_MODIFIER_CONTROL : 0U) |
           ((state & SDL_KMOD_ALT) != 0U ? (uint32_t)EMP_MODIFIER_ALT : 0U);
}

static void send_input(emp_window_t *window, const emp_input_t *input)
{
    const emp_result_t result = emp_window_input(window, input);
    if (result != EMP_OK) {
        emp_log(EMP_LOG_WARNING, "A window ignored an event: %s.", emp_result_text(result));
    }
}

/* Reads the scale and the size from the window, because the size in an old event can be out of date. */
static void update_size(emp_window_t *window)
{
    /* The system can lose the image of the window also if the size is the same. The active screen fills the window.
     * After a failure, there is no visible widget. */
    (void)lv_obj_invalidate(lv_display_get_screen_active(window->display));
    emp_sdl_follow_scale(window);
    int width = 0;
    int height = 0;
    if (!SDL_GetWindowSizeInPixels(window->system_window, &width, &height)) {
        (void)system_error("read the size of a window");
        return;
    }
    send_input(window, &(emp_input_t){.kind = EMP_INPUT_SIZE, .x = (float)width, .y = (float)height});
}

/* A move changes nothing if the window stays on its monitor. */
static void update_position(emp_window_t *window)
{
    if (emp_sdl_window_scale(window->system_window) != emp_display_scale(window->display)) {
        update_size(window);
    }
}

/* Follows the monitor of the window, and the font settings of the user. */
static void update_pixel_order(emp_window_t *window)
{
    send_input(window, &(emp_input_t){
                           .kind = EMP_INPUT_PIXEL_ORDER,
                           .pixel_order = emp_sdl_pixel_order(window->system_window),
                       });
}

/* Returns the key of a text command such as Ctrl+C, or 0. */
static uint32_t to_command(SDL_Keycode key)
{
    switch (key) {
    case SDLK_C:
        return EMP_KEY_COPY;
    case SDLK_X:
        return EMP_KEY_CUT;
    case SDLK_V:
        return EMP_KEY_PASTE;
    case SDLK_A:
        return EMP_KEY_SELECT_ALL;
    default:
        return 0;
    }
}

/* Returns a value of lv_key_t or emp_key_t. Returns 0 for a key without a special meaning, for example a letter: SDL3
 * sends its character in a separate event. */
static uint32_t to_key(const SDL_KeyboardEvent *event)
{
    static const struct {
        SDL_Keycode code;
        uint32_t key;
    } keys[] = {
        {SDLK_UP, LV_KEY_UP},
        {SDLK_DOWN, LV_KEY_DOWN},
        {SDLK_LEFT, LV_KEY_LEFT},
        {SDLK_RIGHT, LV_KEY_RIGHT},
        {SDLK_HOME, LV_KEY_HOME},
        {SDLK_END, LV_KEY_END},
        {SDLK_PAGEUP, EMP_KEY_PAGE_UP},
        {SDLK_PAGEDOWN, EMP_KEY_PAGE_DOWN},
        {SDLK_BACKSPACE, LV_KEY_BACKSPACE},
        {SDLK_DELETE, LV_KEY_DEL},
        {SDLK_RETURN, LV_KEY_ENTER},
        {SDLK_KP_ENTER, LV_KEY_ENTER},
        {SDLK_ESCAPE, LV_KEY_ESC},
        {SDLK_TAB, LV_KEY_NEXT}, /* emp_window_input handles Shift+Tab. */
    };
    if (event->key >= SDLK_F1 && event->key <= SDLK_F12) {
        return (uint32_t)EMP_KEY_F1 + (event->key - SDLK_F1) * 0x100U;
    }
    /* AltGr of some keyboards is Ctrl and Alt together. It makes characters and not commands. */
    if ((event->mod & SDL_KMOD_CTRL) != 0U && (event->mod & SDL_KMOD_ALT) == 0U && to_command(event->key) != 0U) {
        return to_command(event->key);
    }
    for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++) {
        if (keys[i].code == event->key) {
            return keys[i].key;
        }
    }
    return 0;
}

static void send_key(emp_window_t *window, const SDL_KeyboardEvent *event)
{
    window->key_repeats = event->down && event->repeat;
    const uint32_t key = to_key(event);
    if (key != 0U) {
        send_input(window, &(emp_input_t){
                               .kind = EMP_INPUT_KEY,
                               .key = key,
                               .pressed = event->down,
                               .modifiers = to_modifiers(event->mod),
                               .repeated = window->key_repeats,
                           });
    }
}

/* SDL3 sends the text of a key directly after the key. A text without a key, for example from an input method, is not a
 * repeat, thus the value of a key applies only one time. */
static void send_text(emp_window_t *window, const char *text)
{
    const bool repeated = window->key_repeats;
    window->key_repeats = false;
    send_input(window, &(emp_input_t){
                           .kind = EMP_INPUT_TEXT,
                           .text = text,
                           .modifiers = to_modifiers(SDL_GetModState()),
                           .repeated = repeated,
                       });
}

/* Sends the position before each mouse event, because a window can open or move below a mouse that does not move. */
static void move_mouse(emp_window_t *window, float x, float y)
{
    const float density = SDL_GetWindowPixelDensity(window->system_window);
    send_input(window, &(emp_input_t){
                           .kind = EMP_INPUT_MOUSE_MOVE,
                           .x = x * density,
                           .y = y * density,
                           .modifiers = to_modifiers(SDL_GetModState()),
                       });
}

/* SDL3 also sends mouse events for the first finger. */
static bool is_finger(const SDL_Event *event)
{
    switch (event->type) {
    case SDL_EVENT_MOUSE_MOTION:
        return event->motion.which == SDL_TOUCH_MOUSEID;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        return event->button.which == SDL_TOUCH_MOUSEID;
    default:
        return false;
    }
}

static void handle_touch(emp_window_t *window, const SDL_TouchFingerEvent *event)
{
    /* SDL3 also sends mouse events for a pen, and they include the hover position. */
    if (event->touchID == SDL_PEN_TOUCHID || event->touchID == SDL_MOUSE_TOUCHID) {
        return;
    }
    const float width = (float)lv_display_get_horizontal_resolution(window->display);
    const float height = (float)lv_display_get_vertical_resolution(window->display);
    send_input(window, &(emp_input_t){
                           .kind = event->type == SDL_EVENT_FINGER_CANCELED ? EMP_INPUT_TOUCH_CANCEL : EMP_INPUT_TOUCH,
                           .contact = event->fingerID ^ (event->touchID << 32U), /* Two touch screens can use one number. */
                           .pressed = event->type != SDL_EVENT_FINGER_UP,
                           .x = event->x * width,
                           .y = event->y * height,
                           .modifiers = to_modifiers(SDL_GetModState()),
                       });
}

static void handle_mouse_event(emp_window_t *window, const SDL_Event *event)
{
    if (is_finger(event)) {
        return;
    }
    const uint32_t modifiers = to_modifiers(SDL_GetModState());
    switch (event->type) {
    case SDL_EVENT_MOUSE_MOTION:
        move_mouse(window, event->motion.x, event->motion.y);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (event->button.button == SDL_BUTTON_LEFT) {
            move_mouse(window, event->button.x, event->button.y);
            send_input(window, &(emp_input_t){
                                   .kind = EMP_INPUT_MOUSE_BUTTON,
                                   .pressed = event->button.down,
                                   .modifiers = modifiers,
                               });
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        move_mouse(window, event->wheel.mouse_x, event->wheel.mouse_y);
        send_input(window, &(emp_input_t){
                               .kind = EMP_INPUT_MOUSE_WHEEL,
                               .x = event->wheel.x,
                               .y = event->wheel.y,
                               .modifiers = modifiers,
                           });
        break;
    default:
        break;
    }
}

static void handle_window_event(emp_window_t *window, const SDL_Event *event)
{
    switch (event->type) {
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
    case SDL_EVENT_WINDOW_EXPOSED:
    case SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED:
        update_size(window);
        break;
    case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
        emp_window_set_frame_period(window, emp_sdl_frame_period(window->system_window));
        update_pixel_order(window);
        update_position(window);
        break;
    case SDL_EVENT_WINDOW_MOVED:
        update_position(window);
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        update_pixel_order(window); /* The user can return from the settings of the system. */
        break;
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
        send_input(window, &(emp_input_t){.kind = EMP_INPUT_CLOSE, .modifiers = to_modifiers(SDL_GetModState())});
        break;
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
        send_input(window, &(emp_input_t){.kind = EMP_INPUT_MOUSE_LEAVE});
        break;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        send_key(window, &event->key);
        break;
    case SDL_EVENT_TEXT_INPUT:
        send_text(window, event->text.text);
        break;
    case SDL_EVENT_FINGER_DOWN:
    case SDL_EVENT_FINGER_MOTION:
    case SDL_EVENT_FINGER_UP:
    case SDL_EVENT_FINGER_CANCELED:
        handle_touch(window, &event->tfinger);
        break;
    default:
        handle_mouse_event(window, event);
        break;
    }
}

/* The user changed the frequency of a monitor, or turned it. */
static void update_monitors(void)
{
    for (lv_display_t *display = lv_display_get_next(NULL); display != NULL; display = lv_display_get_next(display)) {
        emp_window_t *window = emp_window_of_display(display);
        if (window != NULL) {
            emp_window_set_frame_period(window, emp_sdl_frame_period(window->system_window));
            update_pixel_order(window);
        }
    }
}

static void handle_event(const SDL_Event *event)
{
    if (event->type == SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED || event->type == SDL_EVENT_DISPLAY_ORIENTATION) {
        update_monitors();
        return;
    }
    if (event->type == SDL_EVENT_QUIT) {
        /* The connection to the display server ended. The user closes a window with a different event. */
        (void)emp_quit(); /* It cannot fail on the UI thread. */
        return;
    }
    SDL_Window *system_window = SDL_GetWindowFromEvent(event);
    emp_window_t *window = system_window != NULL ? window_of(system_window) : NULL;
    if (window != NULL) {
        handle_window_event(window, event);
    }
}

/* While the user moves the edge of a window, Windows does not return to handle_events. SDL3 then calls this function on
 * the UI thread each 10 ms or more. For all other events, the thread can be a different one. */
static bool SDLCALL draw_live_size(void *user_data, SDL_Event *event)
{
    (void)user_data;
    if (event->type == SDL_EVENT_WINDOW_EXPOSED && event->window.data1 == 1) {
        emp_windows_begin_callbacks();
        handle_event(event);
        emp_messages_handle();
        (void)lv_timer_handler(); /* It returns the time until the next timer. */
        lv_refr_now(NULL);
        emp_windows_leave_callbacks();
        if (emp_platform_step_must_end()) {
            emp_sdl_end_drag(SDL_GetWindowFromEvent(event));
        }
    }
    return true; /* SDL3 ignores the value. */
}

/* Returns the time for SDL_WaitEventTimeout. A value of -1 has no limit. */
static Sint32 wait_time(uint32_t max_wait_ms)
{
    const uint32_t next_timer = lv_timer_get_time_to_next(); /* LV_NO_TIMER_READY is the largest number. */
    const uint32_t time = next_timer < max_wait_ms ? next_timer : max_wait_ms;
    if (time == LV_NO_TIMER_READY) {
        return -1;
    }
    return time < (uint32_t)SDL_MAX_SINT32 ? (Sint32)time : SDL_MAX_SINT32;
}

static emp_result_t handle_events(uint32_t max_wait_ms)
{
    SDL_Event event;
    bool has_event = SDL_WaitEventTimeout(&event, wait_time(max_wait_ms));
    for (int count = 1; has_event; count++) {
        handle_event(&event);
        emp_focus_end_callbacks(); /* The next event can hide or delete the widget that got the focus now. */
        has_event = count < EVENTS_PER_STEP_MAX && SDL_PollEvent(&event);
    }
    return EMP_OK;
}

static void wake(void)
{
    SDL_Event event = {.type = wake_event};
    /* SDL_PushEvent also calls the event watches, and it first waits until draw_live_size ends. A message handler in
     * draw_live_size that waits for this thread would then block the app. If the event queue is full, the event loop does
     * not wait. */
    (void)SDL_PeepEvents(&event, 1, SDL_ADDEVENT, SDL_EVENT_FIRST, SDL_EVENT_LAST);
}

/* --- Windows --- */

static void close_window(emp_window_t *window)
{
    SDL_DestroyWindow(window->system_window);
    window->system_window = NULL;
    emp_wayland_delete_image(window); /* The window showed the image until now. */
}

static bool set_up_window(emp_window_t *window)
{
    SDL_Window *system_window = window->system_window;
    /* SDL3 sends the characters that the user types only after SDL_StartTextInput. */
    return SDL_SetPointerProperty(SDL_GetWindowProperties(system_window), window_property, window) &&
           emp_sdl_set_min_size(window) && SDL_ShowWindow(system_window) && SDL_StartTextInput(system_window);
}

/* Vulkan needs a flag for each window. */
static SDL_WindowFlags renderer_flags(void)
{
    emp_renderer_info_t info;
    emp_platform_renderer()->get_info(&info);
    return info.renderer == EMP_RENDERER_VULKAN ? SDL_WINDOW_VULKAN : 0U;
}

static bool is_wayland(void)
{
    return SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0;
}

/* Returns the monitor that shows a part of a window at the position of the description, or 0. */
static SDL_DisplayID find_monitor(const emp_window_desc_t *desc)
{
    int count = 0;
    SDL_DisplayID found = 0;
    SDL_DisplayID *monitors = SDL_GetDisplays(&count);
    for (int i = 0; monitors != NULL && i < count && found == 0; i++) {
        const float units = emp_sdl_valid_scale(SDL_GetDisplayContentScale(monitors[i]));
        const SDL_Rect area = {.x = desc->x,
                               .y = desc->y,
                               .w = emp_to_display_pixels(desc->width, units),
                               .h = emp_to_display_pixels(desc->height, units)};
        SDL_Rect bounds;
        found = SDL_GetDisplayBounds(monitors[i], &bounds) && SDL_HasRectIntersection(&area, &bounds) ? monitors[i] : 0;
    }
    SDL_free(monitors);
    return found;
}

static SDL_WindowFlags window_flags(const emp_window_desc_t *desc)
{
    return SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY | renderer_flags() |
           (desc->fixed_size ? 0U : SDL_WINDOW_RESIZABLE) | (desc->borderless ? SDL_WINDOW_BORDERLESS : 0U) |
           (desc->always_on_top ? SDL_WINDOW_ALWAYS_ON_TOP : 0U);
}

/* Returns NULL after an error of SDL3. monitor is 0 if the system selects the position. */
static SDL_Window *create_window(const emp_window_desc_t *desc, SDL_DisplayID monitor, float units)
{
    const SDL_PropertiesID options = SDL_CreateProperties();
    const int x = monitor != 0 ? desc->x : (int)SDL_WINDOWPOS_UNDEFINED;
    const int y = monitor != 0 ? desc->y : (int)SDL_WINDOWPOS_UNDEFINED;
    const bool complete =
        SDL_SetStringProperty(options, SDL_PROP_WINDOW_CREATE_TITLE_STRING, desc->title != NULL ? desc->title : "") &&
        SDL_SetNumberProperty(options, SDL_PROP_WINDOW_CREATE_X_NUMBER, x) &&
        SDL_SetNumberProperty(options, SDL_PROP_WINDOW_CREATE_Y_NUMBER, y) &&
        SDL_SetNumberProperty(options, SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER, emp_to_display_pixels(desc->width, units)) &&
        SDL_SetNumberProperty(options, SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER,
                              emp_to_display_pixels(desc->height, units)) &&
        SDL_SetNumberProperty(options, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, (Sint64)window_flags(desc));
    SDL_Window *system_window = complete ? SDL_CreateWindowWithProperties(options) : NULL;
    SDL_DestroyProperties(options);
    return system_window;
}

static emp_result_t open_window(emp_window_t *window, const emp_window_desc_t *desc, emp_window_size_t *size)
{
    if (is_wayland() && (desc->has_position || desc->always_on_top)) {
        emp_log(EMP_LOG_WARNING, "Wayland ignores the position of a window and always_on_top.");
    }
    /* If the system selects a different monitor, the first event corrects the size. */
    const SDL_DisplayID monitor = desc->has_position ? find_monitor(desc) : 0;
    const float units =
        emp_sdl_valid_scale(SDL_GetDisplayContentScale(monitor != 0 ? monitor : SDL_GetPrimaryDisplay()));
    window->system_window = create_window(desc, monitor, units);
    int width = 0;
    int height = 0;
    if (window->system_window == NULL || !set_up_window(window) ||
        !SDL_GetWindowSizeInPixels(window->system_window, &width, &height)) {
        const emp_result_t result = system_error("open a window");
        close_window(window);
        return result;
    }
    window->floating =
        (emp_floating_size_t){.width = (float)desc->width, .height = (float)desc->height, .scale = units};
    *size = (emp_window_size_t){
        .width = width,
        .height = height,
        .scale = emp_sdl_window_scale(window->system_window),
        .frame_period = emp_sdl_frame_period(window->system_window),
        .pixel_order = emp_sdl_pixel_order(window->system_window),
    };
    return EMP_OK;
}

static emp_result_t set_size(emp_window_t *window, int32_t width, int32_t height)
{
    const float units = emp_sdl_window_units(window->system_window);
    const bool changed = SDL_SetWindowSize(window->system_window, emp_to_display_pixels(width, units),
                                           emp_to_display_pixels(height, units));
    return changed ? EMP_OK : system_error("change the size of a window");
}

static emp_result_t set_title(emp_window_t *window, const char *title)
{
    return SDL_SetWindowTitle(window->system_window, title) ? EMP_OK : system_error("change the title of a window");
}

static emp_result_t set_position(emp_window_t *window, int32_t x, int32_t y)
{
    if (is_wayland()) {
        return EMP_ERROR_NOT_SUPPORTED;
    }
    return SDL_SetWindowPosition(window->system_window, x, y) ? EMP_OK : system_error("move a window");
}

static emp_result_t get_position(const emp_window_t *window, int32_t *x, int32_t *y)
{
    if (is_wayland()) {
        return EMP_ERROR_NOT_SUPPORTED;
    }
    return SDL_GetWindowPosition(window->system_window, x, y) ? EMP_OK : system_error("read the position of a window");
}

/* On Windows and X11, SDL3 shares the image with the system. */
static emp_show_result_t show_with_sdl(const emp_window_t *window, const emp_software_image_t *image, int32_t first_row,
                                       int32_t last_row)
{
    SDL_Surface *surface = SDL_GetWindowSurface(window->system_window);
    if (surface == NULL) {
        return EMP_SHOW_FAILED;
    }
    /* The window can have a new size that the display does not have yet. */
    const int columns = image->width < surface->w ? image->width : surface->w;
    const int rows = (last_row < surface->h ? last_row + 1 : surface->h) - first_row;
    if (rows <= 0) {
        return EMP_SHOW_DONE;
    }
    const size_t row_size = (size_t)image->width * 4U;
    const uint8_t *source = image->pixels + (size_t)first_row * row_size;
    uint8_t *target = (uint8_t *)surface->pixels + (size_t)first_row * (size_t)surface->pitch;
    const SDL_Rect area = {.x = 0, .y = first_row, .w = columns, .h = rows};
    const bool shown = SDL_ConvertPixels(columns, rows, SDL_PIXELFORMAT_XRGB8888, source, (int)row_size, surface->format,
                                         target, surface->pitch) &&
                       SDL_UpdateWindowSurfaceRects(window->system_window, &area, 1);
    return shown ? EMP_SHOW_DONE : EMP_SHOW_FAILED;
}

bool emp_sdl_show_rows(emp_window_t *window, const emp_software_image_t *image, int32_t first_row, int32_t last_row)
{
    const emp_show_result_t result = is_wayland() && emp_wayland_start()
                                         ? emp_wayland_show_rows(window, image, first_row, last_row)
                                         : show_with_sdl(window, image, first_row, last_row);
    if (result == EMP_SHOW_FAILED && !window->show_failed) { /* One message is sufficient, because each frame can fail. */
        (void)system_error("show the image of a window");
    }
    window->show_failed = result == EMP_SHOW_FAILED;
    return result != EMP_SHOW_WAITS;
}

/* --- Start and stop --- */

static uint32_t read_clock(void)
{
    return (uint32_t)SDL_GetTicks(); /* LVGL calculates with time differences, thus the number can start again at 0. */
}

/* The app and the environment variables of SDL3 can select different values. */
static void set_hints(void)
{
    static const char *const hints[][2] = {
        {SDL_HINT_NO_SIGNAL_HANDLERS, "1"},        /* Ctrl+C in a terminal belongs to the app. */
        {SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0"}, /* The app can keep its last window open. */
        {SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1"},   /* Without this hint, the monitor never goes to sleep. */
        {SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1"},  /* A click into a window behind other windows is also a click. */
        /* Without the number lock, the numeric keypad has arrow keys. */
        {SDL_HINT_KEYCODE_OPTIONS, "french_numbers,latin_letters,hide_numpad"},
    };
    for (size_t i = 0; i < sizeof(hints) / sizeof(hints[0]); i++) {
        (void)SDL_SetHintWithPriority(hints[i][0], hints[i][1], SDL_HINT_DEFAULT);
    }
}

static void stop(void)
{
    SDL_RemoveEventWatch(draw_live_size, NULL);
    lv_tick_set_cb(NULL);
    emp_wayland_stop();
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    if (SDL_WasInit(0) == 0U) { /* The app can use SDL3 itself, for example for sound. */
        SDL_Quit();
    }
}

static emp_result_t start(void)
{
    set_hints();
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        return system_error("connect to the display of the system");
    }
    if (SDL_strcmp(SDL_GetCurrentVideoDriver(), "x11") == 0) {
        /* Without this hint, SDL3 shows the image with OpenGL. It then replaces the X11 window at the first frame. */
        (void)SDL_SetHintWithPriority(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0", SDL_HINT_DEFAULT);
    }
    if (wake_event == 0U) {
        wake_event = SDL_RegisterEvents(1);
    }
    if (wake_event == 0U || !SDL_AddEventWatch(draw_live_size, NULL)) {
        const emp_result_t result = system_error("prepare the event queue");
        stop();
        return result;
    }
    lv_tick_set_cb(read_clock);
    return EMP_OK;
}

const emp_window_system_t emp_sdl_window_system = {
    .start = start,
    .stop = stop,
    .open = open_window,
    .close = close_window,
    .set_size = set_size,
    .set_title = set_title,
    .set_position = set_position,
    .get_position = get_position,
    .handle_events = handle_events,
    .wake = wake,
    .set_clipboard = emp_sdl_set_clipboard,
    .read_clipboard = emp_sdl_read_clipboard,
    .draw = NULL,
    .visible = true,
};
