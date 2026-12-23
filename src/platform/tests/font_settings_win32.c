/* The settings are in the registry. Windows can give a process a different key in place of HKEY_CURRENT_USER. */

#include "font_settings.h"

#include <empennage/testkit.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdio.h>
#include <wchar.h>

static const wchar_t test_key[] = L"Software\\Empennage test of the font settings";

const bool font_settings_are_live = true;

bool font_settings_can_apply(void)
{
    BOOL is_smooth = FALSE;
    UINT type = 0;
    const bool result = SystemParametersInfoW(SPI_GETFONTSMOOTHING, 0, &is_smooth, 0) && is_smooth &&
                        SystemParametersInfoW(SPI_GETFONTSMOOTHINGTYPE, 0, &type, 0) &&
                        type == FE_FONTSMOOTHINGCLEARTYPE;
    if (!result) {
        (void)printf("ClearType is off on this computer, thus all text is grayscale.\n");
    }
    return result;
}

/* Returns the name of the primary monitor, where a new window opens, for example "DISPLAY1". */
static const wchar_t *monitor_name(MONITORINFOEXW *info)
{
    *info = (MONITORINFOEXW){.cbSize = sizeof(*info)};
    HMONITOR monitor = MonitorFromPoint((POINT){0}, MONITOR_DEFAULTTOPRIMARY);
    emp_check(GetMonitorInfoW(monitor, (LPMONITORINFO)info) && wcslen(info->szDevice) > 4U, "the monitor has a name");
    return info->szDevice + 4;
}

static void write_value(HKEY key, const wchar_t *name, DWORD value)
{
    emp_check(RegSetValueExW(key, name, 0, REG_DWORD, (const BYTE *)&value, sizeof(value)) == ERROR_SUCCESS,
              "the test writes a setting");
}

void font_settings_use(font_settings_t settings)
{
    static const DWORD pixel_structures[] = {
        [FONT_SETTINGS_RGB] = 1,
        [FONT_SETTINGS_BGR] = 2,
        [FONT_SETTINGS_NO_ORDER] = 0,
        [FONT_SETTINGS_SMOOTHING_OFF] = 1,
    };
    font_settings_end();
    MONITORINFOEXW info;
    wchar_t path[128];
    emp_check(swprintf(path, sizeof(path) / sizeof(path[0]), L"Software\\Microsoft\\Avalon.Graphics\\%ls",
                       monitor_name(&info)) > 0,
              "the path is short");
    HKEY user = NULL;
    HKEY monitor = NULL;
    /* Windows deletes a volatile key at its next start, if the test does not do it. */
    emp_check(RegCreateKeyExW(HKEY_CURRENT_USER, test_key, 0, NULL, REG_OPTION_VOLATILE, KEY_ALL_ACCESS, NULL, &user,
                              NULL) == ERROR_SUCCESS &&
                  RegCreateKeyExW(user, path, 0, NULL, REG_OPTION_VOLATILE, KEY_ALL_ACCESS, NULL, &monitor, NULL) ==
                      ERROR_SUCCESS,
              "the test makes a registry key");
    write_value(monitor, L"PixelStructure", pixel_structures[settings]);
    write_value(monitor, L"ClearTypeLevel", settings == FONT_SETTINGS_SMOOTHING_OFF ? 0U : 100U);
    emp_check(RegOverridePredefKey(HKEY_CURRENT_USER, user) == ERROR_SUCCESS, "the process gets the settings");
    (void)RegCloseKey(monitor);
    (void)RegCloseKey(user);
}

void font_settings_end(void)
{
    emp_check(RegOverridePredefKey(HKEY_CURRENT_USER, NULL) == ERROR_SUCCESS, "the process gets its own settings back");
    (void)RegDeleteTreeW(HKEY_CURRENT_USER, test_key); /* At the first call, the key does not exist. */
}
