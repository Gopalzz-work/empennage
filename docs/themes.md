# Themes

A theme supplies the values of the **design tokens**: colors, radii, text sizes, shadows, font names and the size of a spacing step. A style contains only the names of tokens. Thus an app changes its theme with one call, and all widgets follow.

`emp_start` selects `emp_theme_light`. This code selects the dark theme for all windows:

<!-- code: in a function -->
```c
if (emp_theme_set(&emp_theme_dark) != EMP_OK) {
    /* The old theme stays active, and the log has the reason. */
}
```

- The change is immediate, without transitions. The widgets, their content and the focus stay.
- The background and the text color of a window follow the theme.
- A plain LVGL widget keeps the light colors of LVGL, also for the text of its children. Apply a style to it that sets `bg` and `text_color` with tokens. Without `text_color`, the text in a dark card is almost invisible.
- Empennage does not read the light or dark setting of the system. The app selects the theme.

## Make a theme

A theme names only the values that are different from its base:

```c
static const emp_theme_t brand = {
    .name = "brand",
    .base = &emp_theme_dark,
    .tokens = {
        .color.primary = EMP_TEAL_400,
        .color.primary_foreground = EMP_ZINC_950,
        .radius.md = 10,
    },
};
```

- Without `base`, the other values come from `emp_theme_light`.
- Lengths are logical pixels. A value of 0 is not set, and `EMP_ZERO` forces 0.
- A color is a palette color or `EMP_RGB(0x0F766E)`, but not a different token.
- `emp_theme_set` copies the values, thus the theme can be a local variable.
- **Cost:** if only colors are different, for example between the light and the dark theme, Empennage draws the windows again and calculates no layout. A theme with a different spacing, radius, text size, shadow or font also measures each text. With LVGL 9.6.1, this took more than 100 ms for 1,729 widgets on a desktop computer.
- **Your own LVGL styles:** `emp_theme_set` does not refresh widgets for a change in an `lv_style_t` of the app. Call `lv_obj_report_style_change` for it.
- **Contrast:** components make their hover and pressed colors from the token. Read "Hover and pressed colors" in [styles.md](styles.md#hover-and-pressed-colors) before you select a color.
- **Fonts:** call `emp_font_add` before a theme uses the family. See [fonts.md](fonts.md).

To find good values fast, change a [theme file](theme-files.md) while the app runs.

## Color tokens

A token with `_FOREGROUND` is the text on the area with the same name.

| Token | Use |
| --- | --- |
| `EMP_BACKGROUND`, `EMP_FOREGROUND` | The window |
| `EMP_CARD`, `EMP_CARD_FOREGROUND` | An area on the window |
| `EMP_POPOVER`, `EMP_POPOVER_FOREGROUND` | An area above the UI, for example a dialog |
| `EMP_PRIMARY`, `EMP_PRIMARY_FOREGROUND` | The main action |
| `EMP_SECONDARY`, `EMP_SECONDARY_FOREGROUND` | Other actions |
| `EMP_MUTED`, `EMP_MUTED_FOREGROUND` | A quiet area, and less important text |
| `EMP_ACCENT`, `EMP_ACCENT_FOREGROUND` | The item under the mouse |
| `EMP_DANGER`, `EMP_DANGER_FOREGROUND` | An action that destroys data, and errors |
| `EMP_BORDER`, `EMP_INPUT` | The lines between areas, and the border of an input component |
| `EMP_RING`, `EMP_SELECTION`, `EMP_OVERLAY` | The focus ring, selected text, and the layer behind a dialog |

The other tokens are the values of `radius`, `shadow`, `text_size` and `font` in [tailwind.md](tailwind.md). `emp_tokens_t` in `tokens.h` has all values. A theme cannot add a token.

## Read the values

An app that draws with functions of LVGL needs the value of a color:

<!-- code: in a function -->
```c
lv_color32_t color;
if (emp_color_resolve((emp_color_t)EMP_PRIMARY, &color) == EMP_OK) {
    lv_obj_set_style_line_color(parent, lv_color_make(color.red, color.green, color.blue), LV_PART_MAIN);
}
```

This color does not follow the theme. Read it again after each `emp_theme_set`. `emp_theme_tokens` returns all values of the active theme.
