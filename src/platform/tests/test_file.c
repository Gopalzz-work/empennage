/* A file gets its new content in one step: a reader sees the full old content or the full new content. */

#include <emp_internal/file.h>
#include <empennage/testkit.h>

#include <SDL3/SDL.h>

#include <string.h>

enum { BLOCK_SIZE = 256 * 1024, WRITES = 20, READS_MAX = 1000000 };

static const char path[] = "file_test.bin";
static const char temporary_path[] = "file_test.bin.tmp";

static char buffer[BLOCK_SIZE];

static bool contains(const char *file, const char *text)
{
    size_t length = 0;
    return emp_file_read(file, buffer, sizeof(buffer), &length) == EMP_OK && length == strlen(text) &&
           memcmp(buffer, text, length) == 0;
}

static void check_replace(void)
{
    emp_check(emp_file_replace(path, "first", 5) == EMP_OK && contains(path, "first"), "a new file gets the content");
    emp_check(emp_file_replace(path, "2nd", 3) == EMP_OK && contains(path, "2nd"), "the new content replaces the old one");
    emp_check(!emp_file_state(temporary_path).exists, "no temporary file is left");
}

/* A crash can leave a part of the temporary file. */
static void check_after_crash(void)
{
    emp_check(SDL_SaveFile(temporary_path, "a longer part of the con", 24) && contains(path, "2nd"),
              "the crash did not change the file");
    emp_check(emp_file_replace(path, "third", 5) == EMP_OK && contains(path, "third"), "the next write works");
    emp_check(!emp_file_state(temporary_path).exists, "the old part is gone");
}

static void check_errors(void)
{
    emp_check(SDL_CreateDirectory(temporary_path), "a folder has the name of the temporary file");
    emp_check(emp_file_replace(path, "fourth", 6) == EMP_ERROR_FILE && contains(path, "third"),
              "after an error, the file has its old content");
    emp_check(SDL_RemovePath(temporary_path), "the test removes the folder");

    emp_check(emp_file_replace("no_such_folder/file.bin", "x", 1) == EMP_ERROR_FILE, "a missing folder is an error");

    emp_check(SDL_CreateDirectory("file_test_folder"), "the test makes a folder");
    emp_check(emp_file_replace("file_test_folder", "x", 1) == EMP_ERROR_FILE, "a file cannot replace a folder");
    emp_check(!emp_file_state("file_test_folder.tmp").exists, "the error leaves no temporary file");
    emp_check(SDL_RemovePath("file_test_folder"), "the test removes the folder");
}

/* --- A reader at the same time --- */

typedef struct reader {
    SDL_AtomicInt stops;
    int reads;
    int wrong_reads;
} reader_t;

/* Each version of the file has only equal bytes. On Windows, the file cannot be open for a moment. */
static int SDLCALL read_often(void *data)
{
    static char content[BLOCK_SIZE];
    reader_t *reader = data;
    for (int i = 0; i < READS_MAX && SDL_GetAtomicInt(&reader->stops) == 0; i++) {
        size_t length = 0;
        if (emp_file_read(path, content, sizeof(content), &length) == EMP_OK) {
            const bool is_full = length == sizeof(content) && memcmp(content, content + 1, length - 1U) == 0;
            reader->reads++;
            reader->wrong_reads += is_full ? 0 : 1;
        }
        SDL_Delay(1);
    }
    return 0;
}

static void check_reader(void)
{
    static reader_t reader;
    (void)memset(buffer, 'a', sizeof(buffer));
    emp_check(emp_file_replace(path, buffer, sizeof(buffer)) == EMP_OK, "the file has its first version");
    SDL_Thread *thread = SDL_CreateThread(read_often, "reader", &reader);
    emp_check(thread != NULL, "the reader starts");
    int writes = 0;
    for (int i = 0; i < WRITES; i++) {
        (void)memset(buffer, 'b' + i, sizeof(buffer));
        writes += emp_file_replace(path, buffer, sizeof(buffer)) == EMP_OK ? 1 : 0;
        SDL_Delay(2);
    }
    (void)SDL_SetAtomicInt(&reader.stops, 1);
    SDL_WaitThread(thread, NULL);
    SDL_Log("%d writes, %d reads", writes, reader.reads);
    emp_check(writes > 0 && reader.reads > 0, "both threads use the file");
    emp_check(reader.wrong_reads == 0, "each read gives one full version");
}

int main(void)
{
    (void)SDL_RemovePath(path);
    (void)SDL_RemovePath(temporary_path);
    check_replace();
    check_after_crash();
    check_errors();
    check_reader();
    (void)SDL_RemovePath(path);
    return emp_check_exit_code();
}
