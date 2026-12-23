/* Starts Empennage with the LVGL and the SDL3 of the app. */

#include <SDL3/SDL_version.h>
#include <empennage/empennage.h>
#include <lvgl.h>
#include <stdlib.h>

#if LV_DEF_REFR_PERIOD != 17
#error "This is not the LVGL configuration of the app."
#endif

int main(void)
{
    if (SDL_GetVersion() != SDL_VERSION || emp_start(NULL) != EMP_OK) {
        return EXIT_FAILURE;
    }
    return emp_stop() == EMP_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
