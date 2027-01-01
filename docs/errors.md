# Errors and the log

A function that can fail returns `emp_result_t`. The value is `EMP_OK` or one of the errors below. The log has the details.

A create function of a component returns NULL after an error. `emp_last_error` then has the reason:

<!-- code: in a function
#include <stdio.h>
-->
```c
lv_obj_t *button = emp_button_create(parent, &(emp_button_desc_t){.text = "Save"});
if (button == NULL) {
    (void)printf("No button: %s\n", emp_result_text(emp_last_error()));
}
```

`emp_last_error` is only for the create functions. It keeps its value after a call that succeeds, thus read it only after NULL.

## Error codes

| Code | Meaning | What an app can do |
| --- | --- | --- |
| `EMP_OK` | No error | |
| `EMP_ERROR_ALREADY_STARTED` | Empennage or LVGL runs already | Call `emp_start` one time, and do not call `lv_init` |
| `EMP_ERROR_NOT_STARTED` | `emp_start` did not run or did not end yet, or the app stops | |
| `EMP_ERROR_OUT_OF_MEMORY` | The system or the GPU has no more memory | Stop the app |
| `EMP_ERROR_NOT_SUPPORTED` | This version, this build or this system does not have the function | For `emp_start`: turn on the build option that the log names |
| `EMP_ERROR_INVALID_ARGUMENT` | A mistake in the app, for example a wrong value in a style | Read the log and correct the code |
| `EMP_ERROR_WRONG_THREAD` | The caller is not the UI thread | Use `emp_post`. See [threads.md](threads.md). |
| `EMP_ERROR_LIMIT_REACHED` | A value or a number of objects is above a fixed limit | `limits.h` has the limits |
| `EMP_ERROR_QUEUE_FULL` | Too many messages wait for the UI thread | Send fewer messages |
| `EMP_ERROR_FILE` | The file does not exist, or the system cannot read it | Tell the user |
| `EMP_ERROR_BAD_FORMAT` | The content of a file is damaged or has the wrong format | Tell the user |
| `EMP_ERROR_SYSTEM` | The operating system or SDL3 returned an error | Read its text in the log |
| `EMP_ERROR_NO_VULKAN` | No GPU with Vulkan 1.3 is available. A Vulkan driver that draws with the CPU is not a GPU. | Use `EMP_RENDERER_AUTO` |
| `EMP_ERROR_GPU` | A Vulkan function returned an error | Read its name in the log |
| `EMP_ERROR_GPU_LOST` | The GPU driver reset, and the renderer could not continue | See below |

## Errors while the app runs

`emp_run` returns `EMP_OK` after the user closed all windows. It returns an error if the renderer or the system cannot continue. The app can then save its data, call `emp_stop` and show a message without Empennage.

After a reset of the GPU driver, the renderer repairs itself, and the app gets no error. If 10 tries in approximately 26 seconds fail, `emp_run` returns the error one time. This is usually `EMP_ERROR_GPU_LOST`, but it can also be `EMP_ERROR_NO_VULKAN`, `EMP_ERROR_GPU` or `EMP_ERROR_OUT_OF_MEMORY`. The windows stay open. If the app calls `emp_run` again, the renderer makes a pause of 10 seconds and then tries again. See [renderers.md](renderers.md#driver-reset).

[renderers.md](renderers.md#selection-of-the-renderer) also describes when an app uses the software renderer in place of Vulkan. `emp_renderer_info` tells the app which renderer is active. The result is final only after the first `emp_window_open`.

## The log

The default log function prints warnings and errors to `stderr`. An app without a console needs its own function:

```c
static void write_log(emp_log_level_t level, const char *message, void *user_data)
{
    FILE *file = user_data;
    if (level >= EMP_LOG_WARNING) {
        (void)fprintf(file, "%s\n", message);
        (void)fflush(file);
    }
}
```

Call `emp_log_set(write_log, file)` before `emp_start`, because the most important messages come from the start. During `emp_start` and `emp_stop`, the log function cannot use other functions of Empennage: they return `EMP_ERROR_NOT_STARTED`. A message has 511 bytes or fewer, and it is valid only during the call.

A coding agent can read the last messages while the app runs. See [mcp.md](mcp.md#the-log).

## Debug and release builds

A debug build of Empennage also checks its own invariants and the thread of each call. After a failed check, it writes a message to the log and stops the program with `abort`. A release build (`NDEBUG`) returns an error code where it can.
