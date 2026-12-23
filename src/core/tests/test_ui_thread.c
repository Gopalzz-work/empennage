/* Only the thread that started Empennage can change the UI. */

#include <SDL3/SDL_thread.h>
#include <emp_internal/assert.h>
#include <emp_internal/core.h>
#include <empennage/empennage.h>
#include <empennage/testkit.h>

static unsigned int assertion_count;

static void count_assertion(const char *message)
{
    (void)message;
    assertion_count++;
}

static int SDLCALL call_from_thread(void *data)
{
    (void)data;
    return (int)emp_check_ui_call();
}

static emp_result_t result_on_other_thread(void)
{
    int result = -1;
    SDL_Thread *thread = SDL_CreateThread(call_from_thread, "test", NULL);
    emp_check(thread != NULL, "the thread starts");
    SDL_WaitThread(thread, &result);
    return (emp_result_t)result;
}

int main(void)
{
    emp_assert_set(count_assertion);
    emp_check(emp_check_ui_call() == EMP_ERROR_NOT_STARTED, "a call before the start returns an error");

    emp_check(emp_start(NULL) == EMP_OK, "the start succeeds");
    emp_check(emp_check_ui_call() == EMP_OK, "the thread that started Empennage can call it");
    emp_check(assertion_count == 0U, "a correct call causes no assertion");
    emp_check(result_on_other_thread() == EMP_ERROR_WRONG_THREAD, "a call from a different thread returns an error");
#ifdef NDEBUG
    emp_check(assertion_count == 0U, "a release build has no assertions");
#else
    emp_check(assertion_count == 1U, "a debug build reports the wrong thread with an assertion");
#endif
    emp_check(emp_stop() == EMP_OK, "the stop succeeds");
    emp_assert_set(NULL);
    return emp_check_exit_code();
}
