/* The fixed limits of Empennage. If an app is above a limit, the function returns an error. */

#ifndef EMPENNAGE_LIMITS_H
#define EMPENNAGE_LIMITS_H

enum {
    EMP_WINDOWS_MAX = 16,
    EMP_MESSAGES_MAX = 1024,       /* messages of emp_post that wait for the UI thread */
    EMP_LOG_MESSAGE_MAX = 512,     /* bytes in a log message, with the terminator. A longer message is cut. */
    EMP_TRACKS_MAX = 12,           /* columns or rows of a grid */
    EMP_STYLES_MAX = 16,           /* styles on one part of a widget. A component uses some of these places itself: for its
                                    * base, its variant and its size. */
    EMP_FONT_FAMILY_MAX = 48,      /* bytes in the name of a font family, with the terminator */
    EMP_FONT_FILES_MAX = 32,       /* font files that an app adds */
    EMP_THEME_FILE_MAX = 256 * 1024, /* bytes in a theme file */
    EMP_TABLE_ROWS_MAX = 1000000,  /* rows of a table. LVGL stores a scroll position in 32 bits. */
    EMP_SELECT_ITEMS_MAX = 1000000, /* items of a select, for the same reason */
    EMP_TABLE_COLUMNS_MAX = 256,
    EMP_TABS_MAX = 256,            /* tabs of a tabs component */
    EMP_DIALOG_BUTTONS_MAX = 16,
    EMP_THEME_BASES_MAX = 16       /* base themes of a theme: its base, the base of this theme, and so on */
};

#endif
