/* The settings are X resources. Xlib also reads them from the file that XENVIRONMENT names, and this file is stronger than the
 * resources of the X server. */

#include "font_settings.h"

#include <empennage/testkit.h>

#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>

static const char path[] = "font_settings_test.txt";

const bool font_settings_are_live = false;

bool font_settings_can_apply(void)
{
    const bool result = SDL_strcmp(SDL_GetCurrentVideoDriver(), "x11") == 0;
    if (!result) {
        (void)printf("Only X11 has these settings, thus all text is grayscale.\n");
    }
    return result;
}

void font_settings_use(font_settings_t settings)
{
    static const char *const texts[] = {
        [FONT_SETTINGS_RGB] = "Xft.rgba: rgb\nXft.antialias: 1\n",
        [FONT_SETTINGS_BGR] = "Xft.rgba: bgr\nXft.antialias: true\n",
        [FONT_SETTINGS_NO_ORDER] = "Xft.rgba: none\nXft.antialias: 1\n",
        [FONT_SETTINGS_SMOOTHING_OFF] = "Xft.rgba: rgb\nXft.antialias: 0\n",
    };
    FILE *file = fopen(path, "w");
    const bool written = file != NULL && fputs(texts[settings], file) >= 0;
    emp_check(file != NULL && fclose(file) == 0 && written, "the test writes the settings");
    emp_check(setenv("XENVIRONMENT", path, 1) == 0, "the process gets the settings");
}

void font_settings_end(void)
{
    (void)unsetenv("XENVIRONMENT");
    (void)remove(path);
}
