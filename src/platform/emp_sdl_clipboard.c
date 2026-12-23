/* The clipboard of the operating system, through SDL3. */

#include "window_private.h"

#include <emp_internal/log.h>

#include <SDL3/SDL.h>

static emp_result_t system_error(const char *action)
{
    emp_log(EMP_LOG_ERROR, "SDL3 could not %s the clipboard: %s", action, SDL_GetError());
    return EMP_ERROR_SYSTEM;
}

emp_result_t emp_sdl_set_clipboard(const char *text)
{
    return SDL_SetClipboardText(text) ? EMP_OK : system_error("write to");
}

emp_result_t emp_sdl_read_clipboard(char *buffer, size_t size, size_t *length)
{
    (void)SDL_ClearError(); /* It always returns true. */
    char *text = SDL_GetClipboardText();
    if (text == NULL) {
        return system_error("read");
    }
    /* SDL3 also returns an empty text after an error, for example if a different program uses the clipboard now. */
    const bool failed = text[0] == '\0' && SDL_GetError()[0] != '\0';
    const emp_result_t result =
        failed ? system_error("read") : emp_copy_clipboard_text(text, buffer, size, length);
    SDL_free(text);
    return result;
}
