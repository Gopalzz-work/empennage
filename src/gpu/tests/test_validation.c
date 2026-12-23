/* Each message of the Vulkan validation layer is a failed check. This test causes two messages. They are the subject of the
 * test, thus main compares the exit codes itself. */

#include <SDL3/SDL_thread.h>
#include <emp_internal/gpu.h>
#include <emp_internal/render_driver.h>
#include <empennage/log.h>
#include <empennage/testkit.h>
#include <lvgl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct messages {
    unsigned int count;
    bool on_other_thread;
    SDL_ThreadID ui_thread;
} messages_t;

static void count_message(emp_log_level_t level, const char *message, void *user_data)
{
    messages_t *messages = user_data;
    if (level == EMP_LOG_ERROR && strncmp(message, EMP_VALIDATION_PREFIX, strlen(EMP_VALIDATION_PREFIX)) == 0) {
        messages->count++;
        messages->on_other_thread = messages->on_other_thread || SDL_GetCurrentThreadID() != messages->ui_thread;
    }
}

/* Vulkan does not permit a call with zero fences. A driver does nothing in this call. */
static int SDLCALL call_wrongly(void *data)
{
    (void)data;
    const PFN_vkResetFences reset = (PFN_vkResetFences)emp_gpu_function("vkResetFences");
    return reset(emp_gpu_device()->device, 0, NULL) == VK_SUCCESS ? 0 : 1;
}

static bool expect(bool condition, const char *description)
{
    if (!condition) {
        (void)fprintf(stderr, "FAILED: %s\n", description);
    }
    return condition;
}

int main(void)
{
    messages_t messages = {.ui_thread = SDL_GetCurrentThreadID()};
    emp_log_set(count_message, &messages);
    if (!expect(emp_test_start(NULL) == EMP_OK, "the test app starts")) {
        return EXIT_FAILURE;
    }
    emp_check(emp_test_run(0) == EMP_OK, "the app draws a frame");
    bool passed = expect(emp_check_exit_code() == EXIT_SUCCESS, "correct calls cause no failed check");

    (void)call_wrongly(NULL);
    passed = expect(messages.count == 1U, "the log contains the message immediately") && passed;
    passed = expect(emp_check_exit_code() == EXIT_FAILURE, "the message is a failed check") && passed;

    /* The layer can call back on a different thread, but only the UI thread writes to the log. */
    SDL_Thread *thread = SDL_CreateThread(call_wrongly, "test", NULL);
    passed = expect(thread != NULL, "the thread starts") && passed;
    SDL_WaitThread(thread, NULL);
    passed = expect(messages.count == 1U, "the message of the other thread waits") && passed;
    (void)lv_obj_invalidate(emp_test_screen());
    (void)emp_test_run(0);
    passed = expect(messages.count == 2U, "the next frame writes the message to the log") && passed;
    passed = expect(!messages.on_other_thread, "only the UI thread writes to the log") && passed;

    (void)emp_test_stop();
    emp_log_set(NULL, NULL);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
