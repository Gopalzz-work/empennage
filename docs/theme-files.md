# Theme files

A theme file contains the values of a theme as JSON. A developer changes the file, and the running app shows the new values. The file has the [Design Tokens format 2025.10](https://www.designtokens.org/tr/2025.10/format/), thus design tools can write it.

## Use a file

<!-- code: in a function -->
```c
/* Include <empennage/devtools.h>, and call this after emp_start. */
if (emp_theme_watch("brand.tokens.json") != EMP_OK) {
    /* The log contains the file, the line and the column. */
}
```

- The app needs the library `empennage::devtools`. See "A release build".
- A value that the file does not have comes from the theme that was active before the call.
- After an error, the old theme stays active. The log has one message for each wrong version of the file, for example `brand.tokens.json:12:34: The unit must be "px" or "rem". The theme does not change.`
- The path is UTF-8 and has 319 bytes or fewer.

`examples/theme/brand.tokens.json` is a full example. This is a small one:

```json
{
  "palette": {
    "$type": "color",
    "teal": { "$value": { "colorSpace": "oklch", "components": [0.511, 0.096, 186.391] } }
  },
  "color": {
    "primary": { "$value": "{palette.teal}" }
  },
  "radius": {
    "md": { "$type": "dimension", "$value": { "value": 10, "unit": "px" } }
  }
}
```

## Names of the theme

The groups and tokens have the names of `emp_tokens_t` in `tokens.h`:

| Token | `$type` | Value in the theme |
| --- | --- | --- |
| `color.<name>`, for example `color.card_foreground` | `color` | The color. The alpha becomes the opacity in full percent. |
| `spacing` | `dimension` | One spacing step |
| `radius.<size>`, for example `radius.xl2` | `dimension` | The corner radius |
| `text.<size>.size`, `text.<size>.line_height` | `dimension` | The font size and the line height |
| `shadow.<size>` | `shadow` | The offset, the blur, the spread, and the alpha of the color as the opacity |
| `font.sans`, `font.serif`, `font.mono` | `fontFamily` | The name of the font family. Of an array, the theme uses the first name. |

- **Your own tokens:** put them into a group with a different name, such as `palette`. In the groups `color`, `spacing`, `radius`, `text`, `shadow` and `font`, a token with an unknown name is an error. Thus a typing mistake does not stay hidden.
- **Root tokens:** `color.primary.$root` sets `color.primary`.
- The reader checks the value of your own token only if the theme uses the token. It always checks the JSON, the names, the types and the references of all tokens.

## Supported part of the format

| Part of the format | Support |
| --- | --- |
| Groups, tokens, `$root`, `$type` of a token or a group, `$description`, `$deprecated`, `$extensions` | Yes |
| References such as `"{palette.teal}"`, as the value of a token or of a part of a shadow | Yes, also a reference to a later token and a chain of references |
| Types `color`, `dimension`, `shadow`, `fontFamily` | Yes |
| The other types of the format | Permitted for your own tokens, but the theme cannot use them |
| Units `px` and `rem` | Yes. 1 px is 1 logical pixel, and 1 rem is 16. |
| Color spaces `srgb`, `srgb-linear`, `hsl`, `oklab`, `oklch`, and the component `"none"` | Yes. `"none"` is 0. |
| Color spaces `hwb`, `lab`, `lch`, `display-p3`, `a98-rgb`, `prophoto-rgb`, `rec2020`, `xyz-d65`, `xyz-d50` | No. A theme that uses such a color gets an error. The reader does not use the `hex` value in its place. |
| `$ref` (JSON Pointer) and `$extends` | No. They are an error. |
| An array of shadows, and `"inset": true` | No. LVGL draws one shadow outside the widget. |
| A shadow color that is not black | No. The theme has no color for a shadow. |
| References in an array of font names | No |

- The color becomes the nearest sRGB color, as in the Tailwind palette: a channel outside sRGB is cut to 0 or 255. The test `theme_file_palette` compares all 286 colors of Tailwind with the palette of Empennage.
- The format has no limit for the chroma of `oklch` and for a and b of `oklab`. The reader accepts a chroma from 0 to 1, and a and b from -1 to 1. All sRGB colors have less than 0.4.
- A token with a reference has the type of its last token. If the token also has a `$type`, the two must be equal.
- The file is JSON as in RFC 8259, in UTF-8. The reader rejects comments, a comma before a closing bracket, a name that a group has two times, and the character U+0000. It accepts a byte order mark at the start.

## Limits

The reader works with untrusted files. It allocates no memory and uses no recursion. It needs approximately 25 KB of the stack.

| Limit | Value |
| --- | --- |
| Size of the file | 256 KB (`EMP_THEME_FILE_MAX`) |
| Levels of objects and arrays | 32 |
| Groups and tokens | 1024 |
| Name of a group or a token | 63 bytes |
| Reference | 255 bytes |
| References that follow each other | 32 |
| Name of a font family | 47 bytes |

A file above a limit returns `EMP_ERROR_LIMIT_REACHED`. A length must also have the limits of the theme: 0 to 10000 pixels, 1 to 1024 pixels for a font size, and -10000 to 10000 pixels for the offset and the spread of a shadow.

## How the watch works

- An LVGL timer compares the size and the times of the file each 200 ms. It does not open the file. Between two looks, the event loop waits.
- After a change, the watch waits until the file is the same in two looks. It then reads the file and compares the state again. Thus an editor can write the file in several steps, or replace it with a new file. The app shows a change after 200 to 400 ms.
- If an editor stops for longer than 200 ms in the middle of a file, the watch reads the incomplete file. The missing end is an error, and the old theme stays active.
- If the file is missing or locked, or if there is no memory for it, the log has one warning, and the watch tries again.
- **CPU time:** one look needs approximately 60 µs on Windows and 1 µs on Linux, thus the watch uses 0.3 ms or less of CPU time in one second (0.03 %). The app draws no frame. The test `devtools_theme_watch_idle` proves that an idle app with a watch stays below the limit of an app without a watch.

## A release build

The CMake option `EMP_BUILD_DEVTOOLS` adds the watch. It is off in an app that does not set it. Without the option:

- The headers and the code of `empennage::devtools` do not exist, and the platform module does not contain the functions that look at a file and read it.
- `emp_theme_parse` stays in the library, because it is a part of the theme module. The linker adds it only to an app that calls it.

The test `no_devtools` in `tests/consumer` proves both facts.

An app can supply its theme file in a release and read it without the watch. The app reads the bytes itself:

<!-- code: with
#include <stdio.h>
-->
```c
static bool use_theme(const char *text, size_t length)
{
    emp_theme_t theme = {.name = "brand", .base = &emp_theme_dark};
    emp_theme_error_t error;
    if (emp_theme_parse(text, length, &theme, &error) != EMP_OK) {
        (void)fprintf(stderr, "Line %u: %s\n", (unsigned)error.line, error.message);
        return false;
    }
    return emp_theme_set(&theme) == EMP_OK;
}
```
