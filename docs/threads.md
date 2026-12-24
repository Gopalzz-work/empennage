# Threads

The thread that calls `emp_start` is the **UI thread**. Only this thread can call the functions of Empennage and LVGL. LVGL has no locks, thus a call from a different thread can damage its data.

These functions are the only exceptions:

| Function | Use on a different thread |
| --- | --- |
| `emp_post` | Sends a message to the UI thread |
| `emp_result_text` | Returns the text of an error code |
| `emp_theme_parse` | Reads the content of a theme file |

Most functions of Empennage find a wrong thread. A debug build of Empennage then stops the program, and a release build returns `EMP_ERROR_WRONG_THREAD`. The functions of LVGL do not check the thread.

## Send a result to the UI

A long task on the UI thread stops the window. Do the task on a second thread, and send its result with `emp_post`:

<!-- code: with
#include <stdlib.h>
-->
```c
typedef struct progress {
    lv_obj_t *label;
    int percent;
} progress_t;

/* The UI thread calls this function. It can use all functions of Empennage and LVGL. */
static void show_progress(void *data)
{
    progress_t *progress = data;
    lv_label_set_text_fmt(progress->label, "%d %%", progress->percent);
    free(progress);
}

/* The second thread calls this function. */
static bool send_progress(lv_obj_t *label, int percent)
{
    progress_t *progress = malloc(sizeof(*progress));
    if (progress == NULL) {
        return false;
    }
    *progress = (progress_t){.label = label, .percent = percent};
    if (emp_post(show_progress, progress) != EMP_OK) {
        free(progress); /* The message is not in the queue, thus the data still belongs to this thread. */
        return false;
    }
    return true;
}
```

- **Order:** the messages of one thread keep their order. The UI thread handles each accepted message one time.
- **Full queue:** if 1024 messages wait (`EMP_MESSAGES_MAX`), `emp_post` returns `EMP_ERROR_QUEUE_FULL`. It never waits. Send only the newest state, for example 10 times in one second.
- **Deleted widgets:** the second thread does not know if the UI thread deleted the widget. In this example, the label must exist until the last message. If the app can delete it earlier, keep its pointer in a struct of the UI thread and set it to NULL in an `LV_EVENT_DELETE` callback.
- **Idle app:** a message wakes the event loop.

For a small task that repeats, a timer of LVGL (`lv_timer_create`) is sufficient. It runs on the UI thread.

## Stop the app

**End your threads before you call `emp_stop`:**

1. Tell each thread to end, for example with an atomic flag.
2. Wait for the end of each thread. `emp_post` never waits for the UI thread, thus this wait cannot block the app.
3. Call `emp_stop`. It handles all accepted messages before it closes the windows. Thus a message can still use its widgets and release its data.

If a callback calls `emp_stop`, the stop starts after the current step of the event loop. End the threads before this call also.

After the start of the stop, `emp_post` returns `EMP_ERROR_NOT_STARTED`, and the data belongs to the caller.

**Threads of SDL3:** `emp_stop` can also stop SDL3. `SDL_WaitThread` then returns before a thread that runs ends. This is one more reason to wait for each thread first.
