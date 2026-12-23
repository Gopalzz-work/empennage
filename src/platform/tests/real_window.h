/* Functions for the tests that open a window of the system. */

#ifndef EMP_TEST_REAL_WINDOW_H
#define EMP_TEST_REAL_WINDOW_H

#include <SDL3/SDL_video.h>
#include <stdbool.h>
#include <stdint.h>

/* Returns false and skips the test if this computer cannot show a window. In CI this is a failed check. */
bool emp_test_has_monitor(void);

/* Starts Empennage with the software renderer. The windows do not take the keyboard focus from the user. */
void emp_test_start_window_app(void);

/* Returns the only window of the system that the app opened, or NULL. */
SDL_Window *emp_test_system_window(void);

/* Runs the event loop of the app for this time. */
void emp_test_run_window(uint32_t milliseconds);

#endif
