/* Reads and damages the image that the software renderer shows in a window of the system. */

#ifndef EMP_TEST_WINDOW_IMAGE_H
#define EMP_TEST_WINDOW_IMAGE_H

#include <SDL3/SDL_video.h>
#include <empennage/window.h>
#include <stdbool.h>
#include <stdint.h>

/* Returns true if the last image of the window has the color 0xRRGGBB at a position in display pixels. */
bool emp_test_window_shows(const emp_window_t *window, SDL_Window *system_window, int x, int y, uint32_t color);

/* Makes all pixels of the image black, as if the system lost the image. */
void emp_test_damage_window(const emp_window_t *window, SDL_Window *system_window);

#endif
