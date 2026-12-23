/* A texture that nothing destroyed. A debug build reports its memory at the stop. The messages are the subject of the
 * test, thus main compares the results itself. */

#include <emp_internal/assert.h>
#include <emp_internal/gpu.h>
#include <empennage/log.h>
#include <empennage/testkit.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef NDEBUG
enum { MESSAGES_FOR_LEAK = 0 };
#else
enum { MESSAGES_FOR_LEAK = 1 };
#endif

static unsigned int messages;
static unsigned int assertions;

static void count_message(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    static const char start[] = "GPU memory was not released: ";
    if (level == EMP_LOG_ERROR && strncmp(message, start, sizeof(start) - 1U) == 0) {
        messages++;
    }
}

static void count_assertion(const char *message)
{
    (void)message;
    assertions++;
}

static bool expect(bool condition, const char *description)
{
    if (!condition) {
        (void)fprintf(stderr, "FAILED: %s\n", description);
    }
    return condition;
}

/* Runs an app with two textures. destroyed is the number of textures that it destroys. */
static bool run_app(size_t destroyed)
{
    static const uint32_t pixel = 0xFFFFFFFFU;
    const emp_gpu_texture_desc_t desc = {.width = 1, .height = 1, .format = VK_FORMAT_R8G8B8A8_UNORM};
    emp_gpu_texture_t *textures[2] = {0};
    bool passed = emp_test_start(NULL) == EMP_OK;
    for (size_t i = 0; i < 2U && passed; i++) {
        passed = emp_gpu_texture_create(&desc, &textures[i]) == EMP_OK &&
                 emp_gpu_texture_write(textures[i], (VkRect2D){.extent = {1, 1}}, &pixel, 4) == EMP_OK;
    }
    for (size_t i = 0; i < destroyed && passed; i++) {
        emp_gpu_texture_destroy(textures[i]);
    }
    return emp_test_stop() == EMP_OK && passed;
}

int main(void)
{
    emp_log_set(count_message, NULL);
    emp_assert_set(count_assertion);
    bool passed = expect(run_app(2), "an app with two textures runs");
    passed = expect(messages == 0U && assertions == 0U, "all memory is released") && passed;
    emp_check(true, "the first app ends");
    passed = expect(emp_check_exit_code() == EXIT_SUCCESS, "the validation layers report no leak") && passed;

    passed = expect(run_app(1), "an app with a leak runs") && passed;
    passed = expect(messages == (unsigned int)MESSAGES_FOR_LEAK, "a debug build reports one range") && passed;
    passed = expect(assertions == (unsigned int)MESSAGES_FOR_LEAK, "a debug build has a failed assertion") && passed;
    passed = expect(emp_check_exit_code() == EXIT_FAILURE, "the validation layers report the leak") && passed;

    passed = expect(run_app(2), "the next app runs") && passed;
    emp_assert_set(NULL);
    emp_log_set(NULL, NULL);
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
