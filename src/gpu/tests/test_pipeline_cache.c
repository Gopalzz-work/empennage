/* A file keeps the Vulkan pipelines between two starts of the app. A file that the app cannot use has no effect except a new
 * file. */

#include "../../platform/tests/vulkan_spy.h"

#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <lvgl.h>

#include <SDL3/SDL.h>

#include <stdlib.h>
#include <string.h>

enum {
    WIDTH = 160,
    HEIGHT = 80,
    IDENTITY_SIZE = 40, /* The part of the header that is equal for each file of this driver */
    HEADER_SIZE = 56    /* The part of Empennage at the start of the file. The data of the driver comes after it. */
};

static const char path[] = "pipeline_cache_test.bin";

static vulkan_spy_t *spy;
static unsigned int warnings;

/* The content of a file. data is NULL if the file does not exist. */
typedef struct content {
    unsigned char *data;
    size_t size;
} content_t;

static vulkan_spy_t *load_spy(void)
{
    const char *library_path = getenv("EMP_TEST_VULKAN_SPY");
    SDL_SharedObject *library = library_path != NULL ? SDL_LoadObject(library_path) : NULL;
    const vulkan_spy_fn_t get_spy =
        library != NULL ? (vulkan_spy_fn_t)SDL_LoadFunction(library, "emp_test_vulkan_spy") : NULL;
    emp_check(get_spy != NULL && SDL_SetHint(SDL_HINT_VULKAN_LIBRARY, library_path),
              "the Vulkan library for tests loads");
    return get_spy != NULL ? get_spy() : NULL;
}

static void count_warnings(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    warnings += level != EMP_LOG_INFO ? 1U : 0U;
    SDL_Log("%s", message);
}

static content_t read_content(void)
{
    content_t content = {0};
    content.data = SDL_LoadFile(path, &content.size);
    return content;
}

static bool is_equal(content_t a, content_t b)
{
    return a.data != NULL && b.data != NULL && a.size == b.size && memcmp(a.data, b.data, a.size) == 0;
}

static void start_app(const char *file)
{
    warnings = 0;
    const emp_test_desc_t desc = {
        .config = {.renderer = EMP_RENDERER_VULKAN, .pipeline_cache_file = file}, .width = WIDTH, .height = HEIGHT};
    emp_check(emp_test_start(&desc) == EMP_OK, "the app starts");
    emp_check(emp_button_create(emp_test_screen(), &(emp_button_desc_t){.text = "Save"}) != NULL &&
                  emp_test_run(100) == EMP_OK,
              "the app draws a button");
}

static void stop_app(void)
{
    emp_check(emp_test_stop() == EMP_OK, "the app stops");
    emp_check(spy->open_devices == 0U && spy->open_instances == 0U, "no Vulkan object is left");
}

/* Returns the bytes that the driver got from the file. */
static size_t run_app(const char *file)
{
    spy->pipeline_cache_size = 0;
    start_app(file);
    stop_app();
    return spy->pipeline_cache_size;
}

static void check_without_file(void)
{
    (void)run_app(NULL);
    emp_check(spy->pipeline_caches == 0U && spy->cached_pipelines == 0U, "an app without a path has no pipeline cache");
}

/* The first frame needs a pipeline that emp_start does not make. Thus the file is written later. */
static content_t check_two_starts(void)
{
    char changing_path[sizeof(path)];
    (void)memcpy(changing_path, path, sizeof(path));
    const unsigned int before = spy->pipelines;
    start_app(changing_path);
    changing_path[0] = '\0'; /* The text belongs to the app only until emp_start returns. */
    emp_check(spy->pipeline_cache_size == 0U, "the first start has no data");
    emp_check(spy->pipelines - before >= 2U && spy->cached_pipelines == spy->pipelines - before,
              "all pipelines use the cache");
    stop_app();
    const content_t first = read_content();
    emp_check(first.data != NULL && first.size > HEADER_SIZE && warnings == 0U, "the stop writes the file");

    emp_check(run_app(path) == first.size - HEADER_SIZE, "the driver gets its data at the next start");
    emp_check(warnings == 0U, "the file gives no warning");
    SDL_free(first.data);
    return read_content();
}

/* The driver must not get data from this file, and the app then writes a new file. */
static void check_bad_file(content_t good, const void *data, size_t size, const char *description)
{
    emp_check(SDL_SaveFile(path, data, size), "the test writes the file");
    emp_check(run_app(path) == 0U && warnings == 0U, description);
    const content_t new_content = read_content();
    emp_check(new_content.data != NULL && new_content.size > HEADER_SIZE &&
                  memcmp(new_content.data, good.data, IDENTITY_SIZE) == 0,
              "the app wrote a new file");
    SDL_free(new_content.data);
}

static void check_damaged_files(content_t good)
{
    static const char text[] = "This is not a pipeline cache, but a text that is longer than the header of the file.";
    check_bad_file(good, "", 0, "an empty file has no effect");
    check_bad_file(good, text, sizeof(text), "a file of a different program has no effect");
    check_bad_file(good, good.data, HEADER_SIZE - 1, "a part of the header has no effect");
    check_bad_file(good, good.data, HEADER_SIZE, "a header without data has no effect");
    check_bad_file(good, good.data, good.size - 1U, "a file without its last byte has no effect");
    unsigned char *bad = SDL_malloc(good.size + 1U);
    emp_check(bad != NULL, "the test has memory");
    if (bad == NULL) {
        return;
    }
    (void)memcpy(bad, good.data, good.size);
    bad[good.size] = 0;
    check_bad_file(good, bad, good.size + 1U, "a file with one more byte has no effect");
    const size_t places[] = {0, HEADER_SIZE - 1, HEADER_SIZE, good.size / 2U, good.size - 1U};
    for (size_t i = 0; i < sizeof(places) / sizeof(places[0]); i++) {
        bad[places[i]] ^= 1U;
        check_bad_file(good, bad, good.size, "a file with one wrong bit has no effect");
        bad[places[i]] ^= 1U;
    }
    SDL_free(bad);
    emp_check(run_app(path) > 0U && warnings == 0U, "the last new file works");
}

static void check_other_driver(void)
{
    emp_check(run_app(path) > 0U, "the file works");
    spy->other_driver = true;
    emp_check(run_app(path) == 0U && warnings == 0U, "a different driver does not get the data");
    emp_check(run_app(path) > 0U, "the file is now from the different driver");
    spy->other_driver = false;
    emp_check(run_app(path) == 0U && run_app(path) > 0U, "the first driver also writes a new file");
}

/* A driver reset makes a new cache from the file. */
static void check_reset(void)
{
    start_app(path);
    const unsigned int caches = spy->pipeline_caches;
    const unsigned int others = spy->pipelines - spy->cached_pipelines;
    spy->pipeline_cache_size = 0;
    emp_check(emp_test_reset_gpu() == EMP_OK && emp_test_run(100) == EMP_OK, "the driver resets");
    emp_check(spy->pipeline_caches == caches + 1U && spy->pipeline_cache_size > 0U, "the new device gets the data");
    emp_check(spy->pipelines - spy->cached_pipelines == others, "the new pipelines use the cache");
    stop_app();
    emp_check(run_app(path) > 0U, "the file works after the reset");
}

static void fail(const char *function, unsigned int count)
{
    spy->failing_function = function;
    spy->failure = (vulkan_spy_fault_t){VK_ERROR_OUT_OF_HOST_MEMORY, count};
}

static void check_errors(void)
{
    fail("vkCreatePipelineCache", 1);
    emp_check(run_app(path) == 0U && warnings == 0U, "if the driver refuses the data, the app uses an empty cache");
    fail("vkCreatePipelineCache", UINT32_MAX);
    (void)run_app(path);
    emp_check(warnings == 1U, "without a cache, the app works and writes one warning");
    spy->failing_function = NULL;

    emp_check(SDL_RemovePath(path), "the test removes the file");
    fail("vkGetPipelineCacheData", UINT32_MAX);
    (void)run_app(path);
    emp_check(warnings == 1U && !SDL_GetPathInfo(path, NULL), "without the data, the app writes one warning and no file");
    spy->failing_function = NULL;

    (void)run_app("no_such_folder/cache.bin");
    emp_check(warnings == 1U, "a missing folder gives one warning");
    (void)run_app(".");
    emp_check(warnings == 1U, "a folder gives one warning");
}

/* The time of the file cannot show a write in the same moment, thus the test makes the write impossible. */
static void check_equal_data(void)
{
    static const char temporary_path[] = "pipeline_cache_test.bin.tmp";
    (void)run_app(path);
    (void)run_app(path);
    const content_t before = read_content();
    emp_check(SDL_CreateDirectory(temporary_path), "the app cannot write the file");
    emp_check(run_app(path) > 0U && warnings == 0U, "an app without new pipelines does not write the file");
    emp_check(SDL_RemovePath(temporary_path), "the test removes the folder");
    const content_t after = read_content();
    emp_check(is_equal(before, after), "the file is the same");
    SDL_free(before.data);
    SDL_free(after.data);
}

int main(void)
{
    (void)SDL_RemovePath(path);
    emp_log_set(count_warnings, NULL);
    spy = load_spy();
    if (spy != NULL) {
        check_without_file();
        const content_t good = check_two_starts();
        if (good.data != NULL && good.size > HEADER_SIZE) {
            check_damaged_files(good);
            check_other_driver();
            check_reset();
            check_errors();
            check_equal_data();
        }
        SDL_free(good.data);
    }
    (void)SDL_RemovePath(path);
    return emp_check_exit_code();
}
