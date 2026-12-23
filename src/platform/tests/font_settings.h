/* Font settings of a user, for the tests. Only this process sees them, and the settings of the computer do not change. */

#ifndef EMP_TEST_FONT_SETTINGS_H
#define EMP_TEST_FONT_SETTINGS_H

#include <stdbool.h>

typedef enum font_settings {
    FONT_SETTINGS_RGB,
    FONT_SETTINGS_BGR,
    FONT_SETTINGS_NO_ORDER, /* The monitor has no order. */
    FONT_SETTINGS_SMOOTHING_OFF /* The order is RGB, but the user turned off subpixel text. */
} font_settings_t;

/* true: a running app can read new settings. false: the app must start again. */
extern const bool font_settings_are_live;

/* Returns false if this computer has no subpixel text for all settings. The reason is in the output. */
bool font_settings_can_apply(void);

void font_settings_use(font_settings_t settings);

/* The process sees the settings of the computer again. */
void font_settings_end(void);

#endif
