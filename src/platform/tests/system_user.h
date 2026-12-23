/* The user of the computer, who sees the image of a window and minimizes it. The functions do not use SDL3 or Vulkan to read
 * the image. Thus they show what the window system got. */

#ifndef EMP_TEST_SYSTEM_USER_H
#define EMP_TEST_SYSTEM_USER_H

#include <SDL3/SDL_video.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* A pixel in the content of a window. The position is in display pixels. */
typedef struct system_pixel {
    int x;
    int y;
    uint32_t color; /* 0xRRGGBB */
} system_pixel_t;

/* Reads the image of the window one time and writes the colors of the pixels. The window is not minimized. Returns false
 * after an error. On Windows, each call also causes a "paint" event, thus the app then draws the full window again. On X11,
 * no other window can cover the window. */
bool system_user_sees(SDL_Window *window, system_pixel_t *pixels, size_t count);

/* The app gets the events of the system when it runs. */
void system_user_minimize(SDL_Window *window);
void system_user_restore(SDL_Window *window);

/* Closes the connection to the window system. */
void system_user_stop(void);

#endif
