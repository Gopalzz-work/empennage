/* A change of the theme file changes the theme of the running app. */

#include <emp_internal/assert.h>
#include <emp_internal/memory.h>
#include <empennage/devtools.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>
#include <empennage/theme_file.h>

#include <SDL3/SDL_thread.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

enum { RELOAD_TIME = 600 }; /* milliseconds. After this time, the app uses a new file. */

static const char path[] = "theme_watch.tokens.json";
static const char other_path[] = "theme_watch_other.tokens.json";

static char last_message[EMP_LOG_MESSAGE_MAX];
static unsigned int message_count;

static void keep_message(emp_log_level_t level, const char *message, void *user_data)
{
    (void)user_data;
    if (level >= EMP_LOG_WARNING) {
        (void)snprintf(last_message, sizeof(last_message), "%s", message);
        message_count++;
    }
}

static void write_bytes(const char *file_path, const char *bytes, size_t size)
{
    FILE *file = fopen(file_path, "wb");
    const bool is_written = file != NULL && fwrite(bytes, 1, size, file) == size;
    const bool is_closed = file != NULL && fclose(file) == 0;
    emp_check(is_written && is_closed, "the test writes the file");
}

/* Each version has a new size, because the test writes two files faster than the clock of the file system runs. */
static size_t make_theme(char *text, size_t capacity, int spacing)
{
    static int version = 0;
    version++;
    const int size = snprintf(text, capacity,
                              "{\"spacing\": {\"$type\": \"dimension\",\n"
                              "  \"$value\": {\"value\": %d, \"unit\": \"px\"}}%*s}",
                              spacing, version, "");
    emp_check(size > 0 && (size_t)size < capacity, "the text has space for the file");
    return (size_t)size;
}

static void write_theme(const char *file_path, int spacing)
{
    char text[512];
    write_bytes(file_path, text, make_theme(text, sizeof(text), spacing));
}

static void run(uint32_t milliseconds)
{
    emp_check(emp_test_run(milliseconds) == EMP_OK, "the app runs");
}

static bool has_spacing(float spacing)
{
    return emp_theme_tokens()->spacing == spacing;
}

static void check_first_read(void)
{
    write_theme(path, 5);
    emp_check(emp_theme_set(&emp_theme_dark) == EMP_OK, "the dark theme is active");
    emp_check(emp_theme_watch(path) == EMP_OK && has_spacing(5), "the watch sets the theme of the file");
    emp_check(emp_theme_tokens()->color.background.color == emp_theme_dark.tokens.color.background.color,
              "the other values come from the theme that was active before");
}

static void check_change(void)
{
    static const emp_style_t style = {.pad = 2};
    lv_obj_t *widget = lv_obj_create(emp_test_screen());
    emp_check(emp_style_apply(widget, &style) == EMP_OK, "the widget accepts the style");
    write_theme(path, 6);
    run(RELOAD_TIME);
    emp_check(has_spacing(6) && lv_obj_get_style_pad_top(widget, LV_PART_MAIN) == 12, "a new file changes the widgets");
    write_bytes(path, "{}", 2);
    run(RELOAD_TIME);
    emp_check(has_spacing(4), "a value that is not in the new file is again that of the theme before the watch");
    lv_obj_delete(widget);
}

static void check_idle(void)
{
    run(RELOAD_TIME);
    const uint32_t frames = emp_test_frame_count();
    const uint64_t allocations = emp_test_allocation_count();
    run(2000);
    emp_check(emp_test_frame_count() == frames && emp_test_allocation_count() == allocations,
              "a watch draws no frame and allocates no memory");
}

static void check_two_steps(void)
{
    char text[512];
    const size_t size = make_theme(text, sizeof(text), 8);
    message_count = 0;
    write_bytes(path, "", 0);
    run(210);
    write_bytes(path, text, size / 2U);
    run(210);
    write_bytes(path, text, size);
    run(RELOAD_TIME);
    emp_check(has_spacing(8) && message_count == 0U, "the watch does not use a file that an editor still writes");
}

static void check_new_file(void)
{
    message_count = 0;
    write_theme(other_path, 9);
    emp_check(remove(path) == 0, "the editor deletes the old file");
    run(210);
    emp_check(rename(other_path, path) == 0, "the editor gives the new file its name");
    run(RELOAD_TIME);
    emp_check(has_spacing(9) && message_count == 0U, "an editor can replace the file");

    emp_check(remove(path) == 0, "the test deletes the file");
    run(5000);
    emp_check(has_spacing(9) && message_count == 1U && strstr(last_message, path) != NULL,
              "the theme stays active without its file, and the log has one message");
    write_theme(path, 10);
    run(RELOAD_TIME);
    emp_check(has_spacing(10) && message_count == 1U, "the watch finds the file again");
}

static void check_wrong_file(void)
{
    static const char wrong[] =
        "{\"spacing\": {\"$type\": \"dimension\",\n  \"$value\": {\"value\": 5, \"unit\": \"em\"}}}";
    static char large[EMP_THEME_FILE_MAX + 1];
    message_count = 0;
    write_bytes(path, wrong, strlen(wrong));
    run(5000);
    emp_check(has_spacing(10) && message_count == 1U,
              "a wrong file does not change the theme, and the log has one message");
    emp_check(strstr(last_message, "theme_watch.tokens.json:2:34: The unit must be") != NULL,
              "the log has the file, the line and the column");
    (void)memset(large, ' ', sizeof(large));
    large[0] = '{';
    large[1] = '}';
    write_bytes(path, large, sizeof(large));
    run(RELOAD_TIME);
    emp_check(has_spacing(10) && message_count == 2U && strstr(last_message, "larger than 262144 bytes") != NULL,
              "a file that is too large does not change the theme");
    write_bytes(path, large, EMP_THEME_FILE_MAX);
    run(RELOAD_TIME);
    emp_check(has_spacing(4) && message_count == 2U, "a file at the limit is correct");
}

static void check_wrong_calls(void)
{
    char long_path[400];
    (void)memset(long_path, 'a', sizeof(long_path));
    long_path[sizeof(long_path) - 1U] = '\0';
    write_theme(path, 11);
    run(RELOAD_TIME);
    emp_check(emp_theme_watch(NULL) == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_theme_watch("") == EMP_ERROR_INVALID_ARGUMENT &&
                  emp_theme_watch(long_path) == EMP_ERROR_INVALID_ARGUMENT,
              "the watch needs a path");
    emp_check(emp_theme_watch("does_not_exist.tokens.json") == EMP_ERROR_FILE &&
                  strstr(last_message, "does_not_exist.tokens.json") != NULL,
              "a missing file is an error");
    emp_check(emp_theme_watch(".") == EMP_ERROR_FILE, "a folder is an error");
    write_bytes(other_path, "{\n  \"a\"}", 8);
    emp_check(emp_theme_watch(other_path) == EMP_ERROR_BAD_FORMAT &&
                  strstr(last_message, "theme_watch_other.tokens.json:2:6: ") != NULL,
              "the log has the place of an error in the first read");
    emp_check(has_spacing(11), "the theme does not change");
    write_theme(path, 12);
    run(RELOAD_TIME);
    emp_check(has_spacing(12), "the old watch continues after an error");
}

static void ignore_assertion(const char *message)
{
    (void)message;
}

static int SDLCALL call_on_thread(void *user_data)
{
    (void)user_data;
    const bool is_refused = emp_theme_watch(path) == EMP_ERROR_WRONG_THREAD &&
                            emp_theme_unwatch() == EMP_ERROR_WRONG_THREAD &&
                            emp_inspector_start(0) == EMP_ERROR_WRONG_THREAD &&
                            emp_inspector_stop() == EMP_ERROR_WRONG_THREAD;
    return is_refused ? 1 : 0;
}

static void check_wrong_thread(void)
{
    int is_refused = 0;
    emp_assert_set(ignore_assertion); /* In a debug build, the wrong thread is also an assertion. */
    SDL_Thread *thread = SDL_CreateThread(call_on_thread, "wrong", NULL);
    emp_check(thread != NULL, "the thread starts");
    SDL_WaitThread(thread, &is_refused);
    emp_assert_set(NULL);
    emp_check(is_refused == 1, "only the UI thread can call the functions of the devtools");
}

static void check_second_watch(void)
{
    write_theme(other_path, 13);
    emp_check(emp_theme_watch(other_path) == EMP_OK && has_spacing(13), "a second watch sets its theme");
    write_theme(path, 14);
    run(RELOAD_TIME);
    emp_check(has_spacing(13), "the second watch replaces the first one");
    write_theme(other_path, 15);
    run(RELOAD_TIME);
    emp_check(has_spacing(15), "the second watch finds a change");
    emp_check(emp_theme_unwatch() == EMP_OK && emp_theme_unwatch() == EMP_OK, "the watch stops");
    write_theme(other_path, 16);
    run(RELOAD_TIME);
    emp_check(has_spacing(15), "the theme stays active after the watch");
}

static unsigned int allocations_before_failure;

static bool fails_one_time(size_t size)
{
    (void)size;
    allocations_before_failure--; /* After the failure, the number is very large. */
    return allocations_before_failure == UINT_MAX;
}

/* Each allocation of the start fails one time. */
static void check_failed_start(void)
{
    enum { ALLOCATIONS_MAX = 1000 };
    emp_check(emp_theme_set(&emp_theme_light) == EMP_OK && has_spacing(4), "the light theme is active");
    emp_result_t result = EMP_OK;
    bool is_simulated = true;
    unsigned int failures = 0;
    for (unsigned int i = 0; i < ALLOCATIONS_MAX && is_simulated; i++) {
        allocations_before_failure = i;
        emp_memory_simulate_failure(fails_one_time);
        result = emp_theme_watch(path);
        emp_memory_simulate_failure(NULL);
        is_simulated = allocations_before_failure > ALLOCATIONS_MAX;
        failures += result != EMP_OK ? 1U : 0U;
        if (result != EMP_OK) {
            emp_check(result == EMP_ERROR_OUT_OF_MEMORY && has_spacing(4), "after an error, the theme does not change");
        }
        emp_check(emp_theme_unwatch() == EMP_OK && emp_theme_set(&emp_theme_light) == EMP_OK, "the test starts again");
    }
    emp_check(result == EMP_OK && failures >= 2U, "the watch works without a failure");
}

static bool fails_for_file(size_t size)
{
    return size >= EMP_THEME_FILE_MAX;
}

static void check_change_without_memory(void)
{
    emp_check(emp_theme_watch(path) == EMP_OK, "the watch starts");
    message_count = 0;
    emp_memory_simulate_failure(fails_for_file);
    write_theme(path, 7);
    run(5000);
    emp_check(!has_spacing(7) && message_count == 1U, "the log has one message if there is no memory for the file");
    emp_memory_simulate_failure(NULL);
    run(RELOAD_TIME);
    emp_check(has_spacing(7), "the watch does not lose the change");
    emp_check(emp_theme_unwatch() == EMP_OK, "the watch stops");
}

static void check_new_start(void)
{
    emp_check(emp_theme_watch(path) == EMP_OK, "the watch starts again");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_check(emp_theme_watch(path) == EMP_ERROR_NOT_STARTED && emp_theme_unwatch() == EMP_ERROR_NOT_STARTED,
              "the watch needs an app");
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts again");
    write_theme(path, 17);
    run(RELOAD_TIME);
    emp_check(has_spacing(4), "emp_stop ends the watch");
    emp_check(emp_theme_watch(path) == EMP_OK && has_spacing(17), "a new app can start a watch");
}

int main(void)
{
    emp_check(emp_test_start(NULL) == EMP_OK, "the test app starts");
    emp_log_set(keep_message, NULL);
    check_first_read();
    check_change();
    check_idle();
    check_two_steps();
    check_new_file();
    check_wrong_file();
    check_wrong_calls();
    check_wrong_thread();
    check_second_watch();
    check_failed_start();
    check_change_without_memory();
    check_new_start();
    emp_check(emp_theme_watch(EMP_EXAMPLE_THEME) == EMP_OK, "the example theme file is correct");
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    emp_log_set(NULL, NULL);
    emp_check(remove(path) == 0 && remove(other_path) == 0, "the test deletes its files");
    return emp_check_exit_code();
}
