/* Each window station of Windows has its own clipboard. The test makes a new window station, thus it cannot read or change
 * the clipboard of the user. */

#include "other_program.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <string.h>

const char *const other_program_repaired_text = "a\xEF\xBF\xBD" "b";
const char *const other_program_line_end = "\r\n";

static HWINSTA user_station;
static HWINSTA test_station;
static HDESK user_desktop;
static HDESK test_desktop;

const char *other_program_start(void)
{
    user_station = GetProcessWindowStation();
    user_desktop = GetThreadDesktop(GetCurrentThreadId());
    test_station = CreateWindowStationW(NULL, 0, WINSTA_ALL_ACCESS, NULL);
    if (test_station == NULL || !SetProcessWindowStation(test_station)) {
        return "Windows does not permit a new window station.";
    }
    test_desktop = CreateDesktopW(L"empennage", NULL, NULL, 0, GENERIC_ALL, NULL);
    if (test_desktop == NULL || !SetThreadDesktop(test_desktop)) {
        return "Windows does not permit a new desktop.";
    }
    return NULL;
}

void other_program_stop(void)
{
    (void)SetProcessWindowStation(user_station);
    (void)SetThreadDesktop(user_desktop);
    (void)CloseDesktop(test_desktop);
    (void)CloseWindowStation(test_station);
}

/* The clipboard then owns the memory. */
static bool put(UINT format, const void *data, size_t size)
{
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, size);
    void *target = memory != NULL ? GlobalLock(memory) : NULL;
    if (target == NULL) {
        return false;
    }
    (void)memcpy(target, data, size);
    (void)GlobalUnlock(memory);
    return SetClipboardData(format, memory) != NULL;
}

bool other_program_write(other_content_t content)
{
    static const wchar_t text[] = L"Gr\x00FC\x00DF \x20AC\xD83D\xDE00\r\nb";
    static const wchar_t invalid_text[] = L"a\xDE00" L"b";
    static const struct {
        BITMAPINFOHEADER header;
        DWORD pixel;
    } image = {
        .header = {.biSize = sizeof(BITMAPINFOHEADER), .biWidth = 1, .biHeight = 1, .biPlanes = 1, .biBitCount = 32,
                   .biCompression = BI_RGB, .biSizeImage = 4},
        .pixel = 0x00FF0000,
    };
    if (!OpenClipboard(NULL)) {
        return false;
    }
    bool written = EmptyClipboard() != 0;
    if (content == OTHER_TEXT) {
        written = written && put(CF_UNICODETEXT, text, sizeof(text));
    } else if (content == OTHER_INVALID_TEXT) {
        written = written && put(CF_UNICODETEXT, invalid_text, sizeof(invalid_text));
    } else if (content == OTHER_IMAGE) {
        written = written && put(CF_DIB, &image, sizeof(image));
    }
    return CloseClipboard() != 0 && written;
}

bool other_program_read(char *buffer, size_t size)
{
    if (!OpenClipboard(NULL)) {
        return false;
    }
    HANDLE memory = GetClipboardData(CF_UNICODETEXT);
    const wchar_t *text = memory != NULL ? GlobalLock(memory) : NULL;
    int count = 0;
    if (text != NULL) {
        count = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, -1, buffer, (int)size, NULL, NULL);
        (void)GlobalUnlock(memory);
    }
    return CloseClipboard() != 0 && count > 0;
}
