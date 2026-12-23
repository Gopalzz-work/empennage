/* Each Vulkan function returns an error, one after the other. The app continues, or emp_run returns the error. */

#include "../../platform/tests/vulkan_spy.h"

#include <emp_internal/log.h>
#include <emp_internal/platform.h>
#include <emp_internal/render_driver.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#include <stdlib.h>
#include <string.h>

enum {
    WIDTH = 200,
    HEIGHT = 120,
    FRAME_SIZE = WIDTH * HEIGHT * 4,
    STABLE_TIME = 11000, /* milliseconds. The next error then starts a new series of tries. */
    SERIES_TIME = 26000  /* milliseconds. All tries of a series fail in this time. */
};

static vulkan_spy_t *spy;
static uint8_t expected[FRAME_SIZE];
static uint8_t actual[FRAME_SIZE];
static lv_obj_t *label;

/* --- App --- */

static vulkan_spy_t *load_spy(void)
{
    const char *path = getenv("EMP_TEST_VULKAN_SPY");
    SDL_SharedObject *library = path != NULL ? SDL_LoadObject(path) : NULL;
    const vulkan_spy_fn_t get_spy =
        library != NULL ? (vulkan_spy_fn_t)SDL_LoadFunction(library, "emp_test_vulkan_spy") : NULL;
    emp_check(get_spy != NULL && SDL_SetHint(SDL_HINT_VULKAN_LIBRARY, path), "the Vulkan library for tests loads");
    return get_spy != NULL ? get_spy() : NULL;
}

static void start_app(void)
{
    static const emp_style_t page = {.flow = EMP_COLUMN, .gap = 2, .pad = 3, .bg = EMP_BACKGROUND};
    emp_check(emp_test_start(&(emp_test_desc_t){.width = WIDTH, .height = HEIGHT}) == EMP_OK, "the test app starts");
    emp_check(emp_style_apply(emp_test_screen(), &page) == EMP_OK, "the screen accepts the style");
    label = emp_label_create(emp_test_screen(), &(emp_label_desc_t){.text = "Altitude"});
    (void)emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Save"});
    emp_check(emp_test_run(100) == EMP_OK, "the app runs");
}

static bool capture(uint8_t *pixels)
{
    return emp_platform_renderer()->read_frame(lv_obj_get_display(emp_test_screen()), pixels, FRAME_SIZE) == EMP_OK;
}

static bool shows_ui(void)
{
    return capture(actual) && memcmp(actual, expected, FRAME_SIZE) == 0;
}

/* --- One failure --- */

typedef struct failure {
    const char *function;
    VkResult result;
} failure_t;

/* The first try keeps the Vulkan instance, thus only the later tries call these functions. */
static const failure_t instance_failures[] = {
    {"vkEnumerateInstanceVersion", VK_ERROR_OUT_OF_HOST_MEMORY},
    {"vkCreateInstance", VK_ERROR_INCOMPATIBLE_DRIVER},
    {"vkCreateDebugUtilsMessengerEXT", VK_ERROR_OUT_OF_HOST_MEMORY},
};

/* All functions that the first try calls */
static const failure_t restart_failures[] = {
    {"vkEnumeratePhysicalDevices", VK_ERROR_INITIALIZATION_FAILED},
    {"vkCreateDevice", VK_ERROR_DEVICE_LOST},
    {"vkCreateSemaphore", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateCommandPool", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkAllocateCommandBuffers", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateSampler", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateDescriptorSetLayout", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateDescriptorPool", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateShaderModule", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreatePipelineLayout", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateGraphicsPipelines", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateBuffer", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkAllocateMemory", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkMapMemory", VK_ERROR_MEMORY_MAP_FAILED},
    {"vkBindBufferMemory", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkDeviceWaitIdle", VK_ERROR_DEVICE_LOST},
    {"vkWaitSemaphores", VK_ERROR_DEVICE_LOST},
    /* The first frame after the restart calls these functions. */
    {"vkCreateImage", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkBindImageMemory", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkCreateImageView", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkAllocateDescriptorSets", VK_ERROR_OUT_OF_POOL_MEMORY},
    {"vkResetCommandPool", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkBeginCommandBuffer", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkEndCommandBuffer", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkGetSemaphoreCounterValue", VK_ERROR_DEVICE_LOST},
};

/* skip is the number of calls before the error. Returns false if the renderer did not call the function so often. */
static bool check_restart_failure(const failure_t *failure, unsigned int skip)
{
    emp_check(emp_test_run(STABLE_TIME) == EMP_OK, "the app runs");
    spy->failing_function = failure->function;
    spy->failure = (vulkan_spy_fault_t){failure->result, 1};
    spy->failure_skip = skip;
    emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(500) == EMP_OK, "the app continues after two errors");
    const bool failed = spy->failure.count == 0U;
    spy->failing_function = NULL;
    spy->failure_skip = 0;
    if (!shows_ui()) {
        SDL_Log("%s, call %u", failure->function, skip + 1U);
        emp_check(false, "the window shows the full UI after the errors");
    }
    return failed;
}

/* The driver resets, and the first try to start Vulkan again fails. */
static void fail_first_try(void)
{
    spy->no_devices = true;
    emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(20) == EMP_OK, "the app continues after the first try");
    emp_check(spy->open_devices == 0U, "Vulkan does not run");
    spy->no_devices = false;
}

static void check_instance_failures(void)
{
    for (size_t i = 0; i < sizeof(instance_failures) / sizeof(instance_failures[0]); i++) {
        const failure_t *failure = &instance_failures[i];
        emp_check(emp_test_run(STABLE_TIME) == EMP_OK, "the app runs");
        fail_first_try();
        spy->failing_function = failure->function;
        spy->failure = (vulkan_spy_fault_t){failure->result, 1};
        emp_check(emp_test_run(500) == EMP_OK && spy->failure.count == 0U && shows_ui(), failure->function);
        spy->failing_function = NULL;
    }
}

/* Some programs add a Vulkan layer to each app, and such a layer can lose memory with each instance. */
static void check_kept_instance(void)
{
    emp_check(emp_test_run(STABLE_TIME) == EMP_OK, "the app runs");
    const unsigned int instances = spy->instances;
    emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(500) == EMP_OK && shows_ui(), "the driver resets");
    emp_check(spy->instances == instances, "the first try keeps the Vulkan instance");
    emp_check(emp_test_run(STABLE_TIME) == EMP_OK, "the app runs");
    fail_first_try();
    emp_check(emp_test_run(500) == EMP_OK && shows_ui(), "the second try works");
    emp_check(spy->instances == instances + 1U, "the second try makes a new Vulkan instance");
}

static void check_restart_failures(void)
{
    enum { SKIP_MAX = 40 };
    for (size_t i = 0; i < sizeof(restart_failures) / sizeof(restart_failures[0]); i++) {
        /* Most functions make several objects. The error comes at call 1, 2, 3, 5, 9, 17 and 33. */
        unsigned int skip = 0;
        while (skip < SKIP_MAX && check_restart_failure(&restart_failures[i], skip)) {
            skip = skip < 2U ? skip + 1U : skip * 2U;
        }
        SDL_Log("%s: an error until call %u", restart_failures[i].function, skip);
        emp_check(skip > 0U, restart_failures[i].function);
    }
}

/* --- One failure in a frame without a reset --- */

static const failure_t frame_failures[] = {
    {"vkResetCommandPool", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkBeginCommandBuffer", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkEndCommandBuffer", VK_ERROR_OUT_OF_DEVICE_MEMORY},
    {"vkWaitSemaphores", VK_ERROR_DEVICE_LOST},
    {"vkGetSemaphoreCounterValue", VK_ERROR_DEVICE_LOST},
    {"vkGetSemaphoreCounterValue", VK_ERROR_OUT_OF_HOST_MEMORY},
    {"vkQueueSubmit2", VK_ERROR_DEVICE_LOST},
    {"vkQueueSubmit2", VK_ERROR_OUT_OF_DEVICE_MEMORY},
};

static void set_text(const char *text)
{
    emp_check(emp_label_set_text(label, text) == EMP_OK, "the app changes a text");
}

/* The frame contains the first images of some glyphs. If the GPU does not get them, the renderer must make them again. */
static void check_frame_failures(void)
{
    static uint8_t new_frame[FRAME_SIZE];
    set_text("Speed 0123456789");
    emp_check(emp_test_run(100) == EMP_OK && capture(new_frame), "the renderer has a frame with the new text");
    for (size_t i = 0; i < sizeof(frame_failures) / sizeof(frame_failures[0]); i++) {
        const failure_t *failure = &frame_failures[i];
        set_text("Altitude");
        emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(STABLE_TIME) == EMP_OK && shows_ui(),
                  "the glyph texture does not contain the new text");
        for (int frame = 0; frame < 2; frame++) { /* A frame waits only for the second frame before it. */
            (void)lv_obj_invalidate(emp_test_screen());
            emp_check(emp_test_run(10) == EMP_OK, "the app draws");
        }
        set_text("Speed 0123456789");
        if (strcmp(failure->function, "vkQueueSubmit2") == 0) {
            spy->submit = (vulkan_spy_fault_t){failure->result, 1};
        } else {
            spy->failing_function = failure->function;
            spy->failure = (vulkan_spy_fault_t){failure->result, 1};
        }
        emp_check(emp_test_run(0) == EMP_OK && emp_test_run(30) == EMP_OK, "the app continues");
        emp_check(spy->submit.count == 0U && spy->failure.count == 0U, "the function fails in the frame");
        emp_check(capture(actual) && memcmp(actual, new_frame, FRAME_SIZE) == 0, failure->function);
    }
    spy->failing_function = NULL;
    set_text("Altitude");
    emp_check(emp_test_run(STABLE_TIME) == EMP_OK && shows_ui(), "the app shows the first text again");
}

/* --- A function that always fails --- */

static void count_message(void *user_data)
{
    unsigned int *count = user_data;
    (*count)++;
}

/* Runs the app until emp_run returns an error, but not longer than time milliseconds. Writes the time. */
static emp_result_t run_until_error(uint32_t time, uint32_t *passed)
{
    enum { STEP = 100 };
    emp_result_t result = EMP_OK;
    for (*passed = 0; *passed < time && result == EMP_OK; *passed += STEP) {
        result = emp_test_run(STEP);
    }
    return result;
}

/* The app handles its messages and its input during the tries. */
static void check_series(const char *function, VkResult failure, emp_result_t expected_error)
{
    SDL_Log("%s always fails.", function);
    emp_check(emp_test_run(STABLE_TIME) == EMP_OK, "the app runs");
    fail_first_try();
    spy->failing_function = function;
    spy->failure = (vulkan_spy_fault_t){failure, UINT32_MAX};
    const unsigned int devices = spy->devices;
    emp_check(emp_test_run(1000) == EMP_OK, "the app runs during the tries");
    unsigned int messages = 0;
    emp_check(emp_post(count_message, &messages) == EMP_OK && emp_test_run(10) == EMP_OK && messages == 1U,
              "the app handles its messages");

    uint32_t time = 0;
    emp_check(run_until_error(SERIES_TIME, &time) == expected_error, "the app gets the error after the last try");
    emp_check(time > SERIES_TIME / 2U, "the app does not get the error too early");
    emp_check(spy->devices - devices <= 11U, "the renderer limits the number of tries");
    /* An app that ignores the error does not get it in each step. */
    emp_check(emp_test_run(9000) == EMP_OK, "the renderer makes a pause");
    emp_check(run_until_error(SERIES_TIME + 2000U, &time) == expected_error, "the next series ends with the same error");
    emp_check(spy->devices - devices <= 23U, "the renderer limits the number of tries again");

    spy->failing_function = NULL;
    emp_check(emp_test_run(STABLE_TIME) == EMP_OK && shows_ui(), "the app continues when the GPU works again");
}

static void check_repeated_failures(void)
{
    check_series("vkCreateDevice", VK_ERROR_DEVICE_LOST, EMP_ERROR_GPU_LOST);
    check_series("vkCreateInstance", VK_ERROR_INCOMPATIBLE_DRIVER, EMP_ERROR_NO_VULKAN);
    check_series("vkCreateGraphicsPipelines", VK_ERROR_OUT_OF_DEVICE_MEMORY, EMP_ERROR_OUT_OF_MEMORY);
    check_series("vkCreateImage", VK_ERROR_OUT_OF_DEVICE_MEMORY, EMP_ERROR_OUT_OF_MEMORY);
    check_series("vkEndCommandBuffer", VK_ERROR_OUT_OF_DEVICE_MEMORY, EMP_ERROR_GPU_LOST);
}

/* The GPU has no space for one image. The other items stay visible, and the app gets no error. */
static void check_missing_items(void)
{
    spy->failing_function = "vkAllocateDescriptorSets";
    spy->failure = (vulkan_spy_fault_t){VK_ERROR_OUT_OF_POOL_MEMORY, UINT32_MAX};
    emp_check(emp_test_reset_gpu() == EMP_OK, "the driver resets");
    const uint32_t frames = emp_test_frame_count();
    emp_check(emp_test_run(60000) == EMP_OK, "a frame without some items is not an error for the app");
    emp_check(emp_test_frame_count() - frames <= 14U, "the renderer limits the number of new frames");
    emp_check(capture(actual), "the other items are visible");
    spy->failing_function = NULL;
    (void)lv_obj_invalidate(emp_test_screen());
    emp_check(emp_test_run(10) == EMP_OK && shows_ui(), "the next frame shows all items");
}

int main(void)
{
    spy = load_spy();
    if (spy == NULL) {
        return emp_check_exit_code();
    }
    start_app();
    emp_check(capture(expected), "the renderer has a frame");
    check_frame_failures();
    check_repeated_failures();
    check_missing_items();
    check_restart_failures();
    check_instance_failures();
    check_kept_instance();

    emp_check(emp_test_reset_gpu() == EMP_OK, "the driver resets");
    spy->failing_function = "vkCreateDevice";
    spy->failure = (vulkan_spy_fault_t){VK_ERROR_DEVICE_LOST, UINT32_MAX};
    uint32_t time = 0;
    emp_check(run_until_error(SERIES_TIME, &time) == EMP_ERROR_GPU_LOST, "the app gets the error");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_check(spy->open_instances == 0U && spy->open_devices == 0U, "no Vulkan object is left");
    return emp_check_exit_code();
}
