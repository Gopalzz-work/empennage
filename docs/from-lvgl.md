# From LVGL to Empennage

This page is for a developer who knows LVGL 9. Empennage is a layer on an unmodified LVGL 9.6. Your widgets, events and timers still work, and you can change one widget after the other. [api-guide.md](api-guide.md) has all functions.

## Start and event loop

Empennage replaces the display driver, the input drivers and the loop:

| LVGL | Empennage |
| --- | --- |
| `lv_init`, `lv_deinit` | `emp_start`, `emp_stop`. Do not call the LVGL functions. |
| `lv_sdl_window_create`, `lv_windows_create_display`, `lv_x11_window_create` | `emp_window_open` |
| `lv_sdl_mouse_create`, `lv_sdl_keyboard_create`, `lv_indev_create` | Not necessary. Each window has the mouse, the wheel, touch and the keyboard. |
| `lv_screen_active` | `emp_window_screen(window)`. An app can have more than one window. |
| The loop with `lv_timer_handler` and a delay | `emp_run`. It waits while the app is idle. |
| `lv_tick_set_cb` | Not necessary |
| `lv_lock`, `lv_async_call` from a different thread | `emp_post`. See [threads.md](threads.md). |
| `lv_group_create` for the keyboard | Each window has a group. A component joins it itself, and a plain widget joins it with `emp_focus_join`. |

```c
int main(void)
{
    emp_window_t *window = NULL;
    emp_result_t result = emp_start(NULL);
    if (result == EMP_OK) {
        result = emp_window_open(&(emp_window_desc_t){.title = "App"}, &window);
    }
    if (result == EMP_OK) {
        lv_obj_t *spinner = lv_spinner_create(emp_window_screen(window)); /* a plain LVGL widget */
        result = spinner != NULL ? emp_run() : EMP_ERROR_OUT_OF_MEMORY;
    }
    (void)emp_stop();
    return result == EMP_OK ? 0 : 1;
}
```

## Widgets

| LVGL | Empennage | What is different |
| --- | --- | --- |
| `lv_obj` for a row, a column or a card | `emp_box_create` | No border, space or background without a style, and it does not scroll. |
| `lv_label` | `emp_label_create` | The variant selects the size and the color. |
| `lv_button` with a label | `emp_button_create` | The text is a field. `on_click` also runs for Enter and Space. |
| `lv_checkbox` | `emp_checkbox_create` | |
| `lv_switch` | `emp_switch_create` | The switch can have a text. |
| `lv_slider` | `emp_slider_create` | The values are `double` with a step. `on_commit` runs at the end of a drag. |
| `lv_dropdown` | `emp_select_create` | The items are an array of texts, not one text with line feeds. |
| `lv_textarea` with one line, `lv_spinbox` | `emp_text_input_create` | It has the clipboard and a selection. There is no component for a number. |
| `lv_tabview` | `emp_tabs_create` | `emp_tabs_panel` returns the parent for the content of a tab. |
| `lv_msgbox` | `emp_dialog_create` | It keeps the focus until it closes, and Escape can close it. |
| `lv_table`, `lv_list` for data | `emp_table_create` | The table asks for the text of each visible cell. It can have 1,000,000 rows. |
| `lv_textarea` with more lines, `lv_buttonmatrix`, `lv_roller`, `lv_menu`, `lv_calendar`, `lv_keyboard` | None | Use the LVGL widget. |
| `lv_image`, `lv_bar`, `lv_arc`, `lv_spinner`, `lv_scale`, `lv_line`, `lv_chart`, `lv_canvas`, `lv_led` | None | Use the LVGL widget. |

A component gives its value to a callback. You do not need `lv_event_get_target` or `lv_event_get_user_data`:

```c
static void change_volume(lv_obj_t *slider, double value, void *user_data)
{
    (void)slider;
    lv_bar_set_value(user_data, (int32_t)value, LV_ANIM_OFF);
}

static void add_volume(lv_obj_t *parent)
{
    lv_obj_t *bar = lv_bar_create(parent);
    const emp_slider_desc_t desc = {.accessible_name = "Volume", .on_change = change_volume, .user_data = bar};
    if (bar == NULL || emp_slider_create(parent, &desc) == NULL) {
        /* emp_last_error has the reason if the slider is missing. */
    }
}
```

Do not use the functions of an LVGL widget on a component, except those of `lv_label` on a label. For example, `lv_slider_get_value` does not work with the object of `emp_slider_create`. Use `emp_slider_value`.

## Styles

| LVGL | Empennage |
| --- | --- |
| `lv_style_t` with `lv_style_init` and `lv_style_set_...` | One constant `emp_style_t` |
| `lv_obj_add_style(widget, &style, LV_STATE_HOVERED)` | The block `.hover` in the same style |
| `lv_obj_set_flex_flow`, `lv_obj_set_grid_dsc_array` | `.flow`, `.cols`, `.col_tracks` |
| `lv_pct(50)`, `LV_SIZE_CONTENT` | `EMP_FRACTION(1, 2)`, `EMP_FIT` |
| `lv_color_hex(0x2B7FFF)` | A token, for example `EMP_PRIMARY`, or `EMP_BLUE_500` |
| `lv_theme_default_init` | `emp_theme_set` |
| `lv_font_montserrat_14`, `lv_obj_set_style_text_font` | `.text_size` and `.weight` |

`emp_style_apply` also works on a plain LVGL widget. This bar follows the theme and the display scale:

<!-- code: in a function -->
```c
static const emp_style_t track = {.w = 50, .h = 2, .radius = EMP_RADIUS_FULL, .bg = EMP_MUTED};
static const emp_style_t filled = {.radius = EMP_RADIUS_FULL, .bg = EMP_PRIMARY};

lv_obj_t *bar = lv_bar_create(parent);
if (bar == NULL || emp_style_apply(bar, &track) != EMP_OK ||
    emp_style_apply_part(bar, LV_PART_INDICATOR, &filled) != EMP_OK) {
    /* The log has the reason. */
}
```

## What stays the same

- **Objects:** a component is an `lv_obj_t`. `lv_obj_delete`, `lv_obj_clean`, `lv_obj_set_parent`, `lv_obj_set_hidden` and `lv_obj_set_state` work. LVGL deletes the children with their parent.
- **Events:** `lv_obj_add_event_cb` works on each widget, also on a component.
- **Timers and animations:** `lv_timer_create` and `lv_anim_start` work.
- **Local styles:** `lv_obj_set_style_bg_color` and similar functions are stronger than a style of Empennage. [styles.md](styles.md#order) has the full order.

## What you must change

- **The display scale:** the `lv_` functions use display pixels, thus a plain widget with a fixed size is too small on a monitor with 150%. [display-scale.md](display-scale.md) shows how a plain LVGL widget follows the scale.
- **Dark theme:** a plain widget keeps the light colors of LVGL. Give it a style with `bg` and `text_color`.
- **Focus:** a plain widget is not in the Tab order before `emp_focus_join`. In a new window, no widget has the focus.
- **Your own LVGL:** `lv_conf.h` must obey some rules, and SDL2 cannot be in the same program. See [build.md](build.md#supply-your-own-lvgl-or-sdl3).
- **Old names:** LVGL 9.6 marks `lv_obj_add_flag` and `lv_obj_remove_flag` as old. Use one function for each flag, for example `lv_obj_set_hidden`.
