# Styles and Tailwind CSS

A style is a constant struct with the appearance and the layout of a widget. The names and values follow Tailwind CSS v4. [tailwind.md](tailwind.md) lists each field with its Tailwind utility.

## Write a style

This card is `flex flex-col gap-2 p-4 w-full rounded-lg bg-card text-card-foreground hover:bg-accent md:w-80` in Tailwind:

<!-- code: in a function -->
```c
static const emp_style_t card = {
    .name = "card", /* for the log and the inspector */
    .flow = EMP_COLUMN, .gap = 2, .pad = 4, .w = EMP_FULL, .h = EMP_FIT,
    .radius = EMP_RADIUS_LG, .bg = EMP_CARD, .text_color = EMP_CARD_FOREGROUND,
    .hover = {.bg = EMP_ACCENT},
    .md = {.w = 80},
};

lv_obj_t *widget = emp_box_create(parent, NULL);
if (widget == NULL || emp_style_apply(widget, &card) != EMP_OK) {
    /* The widget does not change. The log names the style and the field with the wrong value. */
} else {
    lv_obj_set_clickable(widget, true); /* A box has no hover state without this call. */
}
```

- **Box:** `emp_box_create` makes a container for a layout. [using-components.md](using-components.md#arrange-components) describes it.
- **Blocks:** a block contains only the fields that change in a state or from a window width. "Order" describes which block is the strongest one.
- **More than one style:** a widget can have 16 styles for each of its parts (`EMP_STYLES_MAX`). A component uses some of them. A later style is stronger. `emp_style_remove` removes a style.
- **Parts:** `emp_style_apply_part` applies a style to one part of an LVGL widget, for example `LV_PART_KNOB`.
- **Copies:** `emp_style_apply` copies the style. A style that is made while the app runs can be a local variable.
- **LVGL:** the functions of LVGL work together with styles, but they use display pixels. `emp_display_scale` gives the factor. [display-scale.md](display-scale.md) shows how a plain LVGL widget follows the scale.
- **Wrong values:** the compiler finds a wrong field name, and a color in a number field. GCC and Clang also find a plain number in a color field, and a keyword of a different field, for example `.items = EMP_ROW`. All other wrong values are an error of `emp_style_apply`, and the log names the field.

## Differences from Tailwind CSS

LVGL draws some values differently:

| Fields | Difference |
| --- | --- |
| `shadow` | LVGL draws one shadow for each widget. The Tailwind shadows `sm`, `md`, `lg` and `xl` have two layers. Empennage draws only the first layer, which is the larger one. The second layer is small and near the edge, thus a shadow of Empennage is a little lighter there. |
| `shadow` | The blur of LVGL is an approximation of the Gaussian blur of CSS. Its size is equal, or up to 1 pixel smaller. The Vulkan renderer uses the same blur. |
| `text_size`, `leading` | CSS puts one half of the additional line height above each line and one half below it. LVGL puts it only between two lines. Thus a text with one line is as high as its font. |
| `tracking` | LVGL uses whole display pixels. At a small font size, the narrow steps are 0. A child with a different text size uses the factor with its own size. |
| `border_color`, `outline_color` | The default in Tailwind is the text color. The default here is the color of the LVGL theme, or black. Set the color together with the width. |
| `shadow_color` | The color replaces the opacity of the shadow, as in Tailwind. To keep a soft shadow, set the opacity of the color also. |
| `backdrop_blur` | LVGL uses the value as the strength of a fast filter. The result is not equal to a Gaussian blur, and it can be different at the left and the right side. |
| `from`, `to` | LVGL mixes sRGB values. Tailwind mixes in the OKLab color space, thus the middle of a gradient can have a different color. |

### Layout

A size includes the padding and the border, as `box-sizing: border-box` in Tailwind. A reverse row starts at the right, and a reverse column starts at the bottom, as in CSS.

| Fields | Difference |
| --- | --- |
| `w`, `h` | Without a value, a widget has the default size of its LVGL class. It does not fill its parent. Use `EMP_FULL` or `EMP_FIT`. |
| `w`, `h` and their limits | LVGL has only whole percents. Empennage rounds `EMP_FRACTION` down, thus the parts of a row always fit: 1/3 is 33 percent and 1/6 is 16 percent. For exact thirds, use a grid or `grow`. |
| `w`, `h` and their limits | `EMP_FULL` and `EMP_FRACTION` include the margin. In CSS, the margin is outside, and the widget is wider than its parent. |
| `items` | The default is `EMP_START`. The default in Tailwind is stretch, which LVGL does not have for flex. Use `EMP_FULL` for the size of the children. In a grid, `items` has no effect. Use `self` for each child. |
| `content` | The default in Tailwind makes the lines of a wrapped flex higher until they fill the container. LVGL keeps the lines together. With `.items = EMP_CENTER`, the result is equal to CSS. |
| `grow` | It works as `flex-1` of Tailwind: the size of the content does not count, but the minimum size does. Values are whole numbers from 1 to 255. LVGL rounds the size to display pixels. |
| `grow` | LVGL does not subtract the margin of a child that grows. The children are then wider than the row. Use `gap` in place of the margin. |
| flex | The children never become smaller (`shrink`). Use `grow` or a maximum size for a child that must fit. |
| `justify` | If the children are wider than the container, `EMP_BETWEEN`, `EMP_AROUND` and `EMP_EVENLY` put them on top of each other. CSS starts at the first edge. |
| `justify` | A single child of a reverse row with `EMP_BETWEEN` is at the left. In CSS, it is at the right. |
| `flow` | A reverse row or column cannot wrap. |

#### Grid

A child without `col_start` and `row_start` gets the next free cell, in the row order of CSS (`grid-auto-flow: row`). A child with only one of the two values also follows the rules of CSS. A grid without `cols` has one column. A grid adds rows for the children that need them, and an added row is as high as its children.

| Fields | Difference |
| --- | --- |
| `justify_self`, `self` | The default is `EMP_START`. In CSS, a child without a size fills its cell. Use `EMP_STRETCH`. |
| `w`, `h` of a child | `EMP_FULL` and `EMP_FRACTION` are parts of the grid, not of the cell. Use `EMP_STRETCH` to fill the cell. |
| `cols`, `rows`, `EMP_FR` | A grid with the size `EMP_FIT` has no free space to share. Each track is then as large as its own content. In CSS, equal tracks stay equal. |
| `EMP_FR` | The number of shares is a whole number from 1 to 99. |
| `EMP_FIT` in a track | In LVGL 9, only children that cover one track count for its size. The track does not grow to fill the container. |
| `col_start`, `col_span` | A grid does not add columns. A child outside the last column moves into it, and a span ends at the last column. If a child has only `row_start` and its row has no free cell, the child covers the last columns of the row. |
| rows | A grid can have 128 rows. All other children go into the last row, and the log has a warning. |

A cell of `lv_obj_set_grid_cell` is stronger than the style. The other children do not use this cell.

## Transitions

`transition`, `duration`, `delay` and `ease` describe how a widget changes to a block. As in CSS, the values of the block that becomes active apply: a `duration` in `hover` is for the change to hover, and the one in the base block is for the way back. The defaults are those of Tailwind: 150 ms and `EMP_EASE_IN_OUT`. The curves are also those of Tailwind.

| Value | What changes smoothly |
| --- | --- |
| `EMP_TRANSITION_COLORS` | `bg`, `from`, `to`, `border_color`, `outline_color`, `text_color` |
| `EMP_TRANSITION_OPACITY` | `opacity` |
| `EMP_TRANSITION_ALL` | The colors, `opacity`, `shadow`, `radius`, `border`, `outline`, `outline_offset`, `w`, `h` and their limits, `left`, `top`, `translate_x`, `translate_y`, `gap`, padding and margin |
| `EMP_TRANSITION_NONE` or not set | Nothing. A `duration` alone starts no transition. In CSS, it does. |

All other fields change immediately, for example the font, `tracking`, `flow`, the tracks of a grid and `backdrop_blur`. If a widget has a `transition` in the base block only, it applies to all states.

**A new direction.** If the state changes during a transition, the next transition starts with the value of that moment. A property whose target stays the same continues without a new start. CSS makes the way back shorter if the first change was not complete. Empennage uses the full duration.

**Sizes.** `EMP_FRACTION` and `EMP_FULL` also change smoothly, and they mix with sizes in steps. Empennage calculates them in display pixels from the size of the parent at each moment, because LVGL has only whole percents. The change is immediate in these cases:

- One of the two values is `EMP_FIT` or not set. CSS has the same rule for `fit-content`.
- The value is a percentage, and the parent has the size `EMP_FIT` in that direction.

**Colors.** A background that appears or disappears keeps its color and changes only its opacity. The same applies to a border, an outline and a shadow. Empennage mixes sRGB values, and Tailwind mixes in the OKLab color space. A gradient changes smoothly only into a gradient with the same direction.

**Only a new state starts a transition.** These changes are immediate, and they also end a transition that runs:

- A new theme. All widgets would otherwise change at the same time, and a large UI would calculate all its values again in each frame. Tailwind apps often stop the transitions for a new theme for the same reason.
- `emp_style_apply`, `emp_style_remove`, a new display scale, and a window width that selects different blocks.
- A change before the screen showed the widget with its style. Thus a new disabled button does not fade.

**LVGL styles.** A transition can also start or end with a value from the LVGL theme. If the app sets the same property with a local LVGL style, such as `lv_obj_set_style_bg_color`, the change back to the state of the local style is immediate.

### Reduced motion

With reduced motion, each change is immediate. `emp_motion_set` selects it, or full motion, or the setting of the system, which is the default.

| System | Setting |
| --- | --- |
| Windows | Settings, Accessibility, Visual effects, Animation effects (`SPI_GETCLIENTAREAANIMATION`) |
| Linux | `reduced-motion` of the desktop portal (`org.freedesktop.appearance`). If the portal does not have it: `enable-animations` of GNOME, which the portal also supplies. |

- Empennage reads the setting one time, in `emp_start`. A later change applies after a new start of the app.
- On Linux, the setting needs `libdbus-1.so.3`, a session bus and a desktop portal. Without one of them, or if the desktop supplies neither value, the app has full motion. Empennage does not read the files of a desktop, such as those of KDE.
- If the portal does not answer, `emp_start` waits 0.3 seconds for each of the two values.

## States

- `focus` is `:focus-visible` of CSS. A mouse click on a button does not show it. In a new window, no widget has the focus until the user presses Tab, clicks a widget, or the app calls `lv_group_focus_obj`.
- LVGL gives the hover state and the pressed state only to the top clickable widget at the pointer. In CSS, the parents also get them. A label is not clickable, thus a button with a label works as in CSS. For other children, call `lv_obj_set_clickable(child, false)`.
- A child without its own text fields inherits the text of the state of its parent. A child that sets a font field, such as `weight`, inherits the other font fields only from the base and width blocks of its parent.

## Colors

Tailwind defines its palette as OKLCH values. Empennage contains the nearest sRGB colors. Some palette colors are outside sRGB, and a monitor with more colors shows them stronger in a browser.

### Hover and pressed colors

`mix` makes a hover or pressed color from each other color. Thus a theme needs only one color for each area:

```c
static const emp_style_t save_button = {
    .bg = EMP_PRIMARY, .text_color = EMP_PRIMARY_FOREGROUND,
    .hover = {.bg = EMP_PRIMARY, .bg.mix = 15},
    .pressed = {.bg = EMP_PRIMARY, .bg.mix = 30},
};
```

- `mix` is the percentage of `EMP_FOREGROUND` in the color. It is `color-mix(in srgb, <color>, <foreground> 15%)` of CSS. The area becomes darker in a light theme and lighter in a dark theme.
- `mix` changes the color first, then `opacity` applies. A transparent color stays transparent.
- Do not use `opacity` for this. The window shows through, and the contrast of white text on `EMP_PRIMARY` then goes below the limit of WCAG AA.
- **Contrast in your own theme:** `mix` moves the area nearer to `foreground`, and the text on the area does not change. The contrast increases only if the text is different from `foreground`: light text on a filled button in a light theme, or dark text in a dark theme. If your theme has a yellow `primary` with dark text in a light theme, each step of `mix` decreases the contrast. Then calculate the contrast for the mixed color, or select a lighter `primary`.

## Order

The inspector shows the result of these rules for each value of a widget. See `docs/inspector.md`.

- A field with the value 0 is not set. `EMP_ZERO` forces 0. For a token, use its value for "nothing", such as `EMP_RADIUS_NONE` or `EMP_TRANSPARENT`.
- A style of Empennage is stronger than the theme of LVGL. A local style, such as from `lv_obj_set_style_pad_top`, is stronger than Empennage. An LVGL style that the app adds after the first Empennage style also stays stronger.
- The order of the blocks is base, `sm`, `md`, `lg`, `hover`, `focus`, `pressed`, `disabled`. It comes before the order of the styles: the `hover` block of an earlier style is stronger than the base block of a later style.
- LVGL compares the state before the source of a value. Thus a value of the LVGL theme for a state, such as its outline for the keyboard focus, can be stronger than a base value of Empennage. Set the field in the block of that state also, or call `lv_obj_remove_style_all` before the first style. For the same reason, a local style without a state is weaker than a style that has a block for the active state and sets the same field in any block. Exceptions are the tracks and the cell position of a grid: `lv_obj_set_grid_dsc_array` and the position of `lv_obj_set_grid_cell` are always stronger.
- The children inherit each text field separately. A child can set only `weight` and inherit `text_size`. If the app moves a widget with `lv_obj_set_parent`, the widget and its children keep the old inherited font, line height and letter space until the next style change or display change.

## Change a style in an event

A callback of a widget can apply and remove styles of this widget, and it can then delete the widget. Two cases are not safe with LVGL 9.6.1, because LVGL then reads released memory:

- In one event, the app applies the first style of the widget, calls `lv_anim_delete(widget, NULL)` and deletes the widget.
- In one event, the app itself adds a callback to the widget with `lv_obj_add_event_cb` and deletes the widget.

A callback for `LV_EVENT_STYLE_CHANGED` must not delete its widget during `emp_theme_set` if the new theme has a different size, for example a different spacing. LVGL then reads the deleted widget. With new colors only, it is safe.

If you call `lv_obj_update_layout` in the event in which a widget becomes a grid, its children have no cells yet. They have them in the next frame.
