/* The user moves the edge of a window on Windows. Windows then runs its own event loop inside of the event loop of the app.
 * The test starts this loop with the message of the system menu, thus it does not move the mouse of the user. */

#include "real_window.h"
#include "test_thread.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

enum {
    RIGHT_EDGE = 2,      /* The low bits of SC_SIZE select the edge. winuser.h has no name for them. */
    DRAG_TIME_MAX = 3000 /* milliseconds. Then the test ends the drag itself. */
};

typedef struct drag {
    emp_window_t *window;
    HWND handle;
    DWORD ui_thread;
    emp_message_fn_t handler;
    unsigned int handled;
    bool handled_in_drag;
    SDL_AtomicInt ended;
    bool ended_by_test;
    emp_result_t post_result;
} drag_t;

static bool is_dragged(DWORD ui_thread)
{
    GUITHREADINFO info = {.cbSize = sizeof(info)};
    return GetGUIThreadInfo(ui_thread, &info) != 0 && (info.flags & GUI_INMOVESIZE) != 0U;
}

/* Sends the message after the start of the drag. If the drag does not end, this thread ends it as a user. */
static void send_in_drag(void *data)
{
    drag_t *drag = data;
    const ULONGLONG start_time = GetTickCount64();
    while (!is_dragged(drag->ui_thread) && GetTickCount64() - start_time < DRAG_TIME_MAX) {
        emp_test_thread_sleep();
    }
    drag->post_result = emp_post(drag->handler, drag);
    while (SDL_GetAtomicInt(&drag->ended) == 0 && GetTickCount64() - start_time < DRAG_TIME_MAX) {
        emp_test_thread_sleep();
    }
    if (SDL_GetAtomicInt(&drag->ended) == 0) {
        drag->ended_by_test = true;
        (void)PostMessageW(drag->handle, WM_CANCELMODE, 0, 0); /* If the window is closed already, the drag ended. */
    }
}

/* Drags the edge of a new window until the handler ends emp_run. */
static drag_t run_drag(emp_message_fn_t handler)
{
    drag_t drag = {.handler = handler, .ui_thread = GetCurrentThreadId()};
    emp_check(emp_window_open(&(emp_window_desc_t){.title = "Empennage drag test", .width = 320, .height = 240},
                              &drag.window) == EMP_OK,
              "a window opens");
    emp_test_run_window(100);
    drag.handle = SDL_GetPointerProperty(SDL_GetWindowProperties(emp_test_system_window()),
                                         SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    emp_check(PostMessageW(drag.handle, WM_SYSCOMMAND, SC_SIZE | RIGHT_EDGE, 0) != 0, "the drag starts");
    emp_test_thread_t thread;
    emp_test_thread_start(&thread, send_in_drag, &drag);
    emp_check(emp_run() == EMP_OK, "emp_run ends without an error");
    (void)SDL_SetAtomicInt(&drag.ended, 1);
    emp_test_thread_join(&thread);
    emp_check(drag.post_result == EMP_OK && drag.handled == 1U && drag.handled_in_drag,
              "a message runs while the user drags the edge");
    emp_check(!drag.ended_by_test && !is_dragged(drag.ui_thread), "the handler ends the drag");
    return drag;
}

static void note_message(drag_t *drag)
{
    drag->handled++;
    drag->handled_in_drag = is_dragged(drag->ui_thread);
}

static void quit(void *data)
{
    note_message(data);
    emp_check(emp_quit() == EMP_OK, "the handler calls emp_quit");
}

static void close_window(void *data)
{
    drag_t *drag = data;
    note_message(drag);
    emp_check(emp_window_close(drag->window) == EMP_OK, "the handler closes the window");
}

static void stop(void *data)
{
    note_message(data);
    emp_check(emp_stop() == EMP_OK, "the handler stops the app");
}

int main(void)
{
    emp_test_start_window_app();
    drag_t drag = run_drag(quit);
    emp_check(emp_window_screen(drag.window) != NULL, "the window stays open after emp_quit");
    emp_check(emp_window_close(drag.window) == EMP_OK, "the window closes");
    drag = run_drag(close_window);
    emp_check(emp_window_screen(drag.window) == NULL && IsWindow(drag.handle) == 0, "the window is closed");
    (void)run_drag(stop);
    emp_check(emp_quit() == EMP_ERROR_NOT_STARTED && SDL_WasInit(0) == 0U, "the app is stopped");
    return emp_check_exit_code();
}
