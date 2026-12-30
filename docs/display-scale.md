# Plain LVGL widgets and the display scale

The user of a monitor with small pixels sets a display scale in the system, for example 150%. Empennage opens each window in the real pixels of the monitor, thus text and lines are sharp.

- **Styles and components** use logical pixels. They follow the display scale.
- **The `lv_` functions** use display pixels. A plain LVGL widget with a fixed size or a bitmap font does not follow the scale. At 150%, it has two thirds of the size that it should have.

An app that moves from the SDL driver of LVGL to Empennage meets this at once.

## Sizes

The best way is a style: `emp_style_apply` also works on a plain LVGL widget. See [styles.md](styles.md).

If you set a size with an `lv_` function, change logical pixels into display pixels with `lv_display_dpx`. Empennage sets the DPI of each display to 160 * scale, thus `lv_display_dpx(display, n)` is `n * scale`, rounded. The scale changes when the user moves the window to a different monitor. The display then gets `LV_EVENT_RESOLUTION_CHANGED`, and the app must set the size again:

<!-- code: part of src/platform/tests/test_plain_widget_scale.c -->
```c
/* The sizes in logical pixels: 200 x 40 */
static void set_bar_size(lv_obj_t *bar)
{
    const lv_display_t *display = lv_obj_get_display(bar);
    lv_obj_set_size(bar, lv_display_dpx(display, 200), lv_display_dpx(display, 40));
}

static void change_scale(lv_event_t *event)
{
    set_bar_size(lv_event_get_user_data(event));
}

static lv_obj_t *create_bar(lv_obj_t *parent)
{
    lv_obj_t *bar = lv_bar_create(parent);
    if (bar == NULL) {
        return NULL;
    }
    set_bar_size(bar);
    if (lv_display_add_event_cb(lv_obj_get_display(bar), change_scale, LV_EVENT_RESOLUTION_CHANGED, bar) == NULL) {
        lv_obj_delete(bar);
        return NULL;
    }
    return bar;
}

/* The display does not know the widget. Without this step, it calls change_scale with a deleted widget. */
static void delete_bar(lv_obj_t *bar)
{
    (void)lv_display_remove_event_cb_with_user_data(lv_obj_get_display(bar), change_scale, bar);
    lv_obj_delete(bar);
}
```

- Use `lv_display_dpx`, not `lv_dpx`. `lv_dpx` uses the default display, but each window has its own display and scale.
- `lv_display_dpx` returns 1 for a negative number. For a negative offset, multiply by `emp_display_scale(display)`.
- The display also gets this event when only the size of the window changes. One change of the scale can send it two times.

## Text

A bitmap font of LVGL, for example `lv_font_montserrat_14`, has a fixed number of display pixels. Use `emp_label_create`, or apply a style with `text_size` to the plain widget. Empennage then selects the font for the scale.

## Workaround on Windows

If you cannot change all sizes now, Windows can enlarge the full window. Call this function of SDL3 before `emp_start`:

`SDL_SetHint("SDL_WINDOWS_DPI_AWARENESS", "unaware")`

Your app must link `SDL3::SDL3` for this call. The workaround has these limits:

- The text is less sharp.
- It applies to all windows of the program.
- The public headers of SDL3 do not name this hint, thus a later version of SDL3 can remove it.
- There is no such workaround for Wayland.
