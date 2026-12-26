# Inspector

The inspector shows the box, the styles and the final values of a widget while the app runs. It is a part of the library `empennage::devtools`:

<!-- code: in a function -->
```c
/* Include <empennage/devtools.h>, and call this after emp_start. 0 is the F12 key. */
if (emp_inspector_start(0) != EMP_OK) {
    /* The app continues without the inspector. */
}
```

## Use

1. Press F12. The panel opens in the window that has the keyboard.
2. Click a widget. A widget that does not react to a click is also possible. Click the same place again to select the parent. A click on the text of a button selects the button. To select the text itself, click the same place again until the selection starts again after the last parent.
3. Turn the wheel to scroll the panel.
4. Press F12 again to close the inspector.

The inspector is open in one window at a time. While it is open, this window of the app gets no mouse, no wheel and no fingers. Thus a widget keeps its hover state: move the mouse over a button, press F12 and click the button to see its `hover` values. The app still gets all other keys.

## Colors of the overlay

| Color | Area |
| --- | --- |
| Orange | Margin |
| Yellow | Border |
| Green | Padding |
| Blue | Content |

## Panel

The first lines have the type, the size, the position and the states of the widget, its four areas, and the names of its styles. The last style is the strongest one. Give each style a `name`, because a style without one is "(no name)".

The table has one line for each final value. All lengths are logical pixels.

| Column | Content |
| --- | --- |
| 1 | The field of `emp_style_t`. A field for more than one side has a line for each side, for example `pad_t` for `pad`. `bg_opa` and similar names are LVGL properties: they have a line only if the opacity does not come from the source of the color. |
| 2 | The value as the style has it, and the result in the active theme |
| 3 | The source |

| Source | Meaning |
| --- | --- |
| `card, hover` | The block `hover` of the style `card` |
| `local LVGL style` | A call such as `lv_obj_set_style_pad_top` or `lv_obj_set_size` |
| `LVGL` | The LVGL theme, the default size of the widget type, or an LVGL style that the app added |
| `changing` after one of these | A transition runs. The value is the one on the screen, and the source is that of the end value. |
| `inherited` after one of these | The value comes from a parent. The style and the block are those of the parent. |

`docs/styles.md` describes which source is the strongest one. If a widget has more than one part, for example the knob of a slider, each part has its own lines.

## Limits

- LVGL does not tell which one of its own styles supplied a value. If the LVGL theme and a local style have the same value, the source can be the wrong one of the two. The source is always correct for a style of Empennage.
- The overlay does not follow `transform` styles of LVGL, such as a rotation.
- A child outside its parent (`lv_obj_set_overflow_visible`) cannot be selected with a click there.

## An app without the inspector

The library `empennage` contains no code of the inspector if `EMP_BUILD_DEVTOOLS` is off. This is the default for an app. If the option is on, an app without `empennage::devtools` contains none either. The test `no_devtools` in `tests/consumer` proves the first statement.
