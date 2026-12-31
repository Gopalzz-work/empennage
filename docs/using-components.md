# Components

A component is a ready-made UI part with its behavior, its variants and its states. All components work with the mouse, a touch screen and the keyboard, and they follow the theme. The app in `examples/gallery` shows them. To add a component to Empennage, read [components.md](components.md).

| Component | Header | Variants | Callbacks |
| --- | --- | --- | --- |
| Button | `button.h` | Primary, secondary, outline, ghost, danger | `on_click` |
| Label | `label.h` | Body, title, heading, caption, muted | None |
| Box, for the layout of other widgets | `box.h` | | None |
| Checkbox | `checkbox.h` | | `on_change` |
| Switch | `switch.h` | | `on_change` |
| Slider | `slider.h` | | `on_change`, `on_commit` |
| Select | `select.h` | | `on_change` |
| Tabs | `tabs.h` | Underline, pill | `on_change` |
| Text input, one line | `text_input.h` | | `on_change`, `on_submit` |
| Dialog | `dialog.h` | Default, danger | `on_select` |
| Table | `table.h` | | `get_cell`, `on_select` |

`empennage/empennage.h` includes all headers. The comments in a header are the reference of its component. `component.h` has the rules for all of them.

## Create a component

Each component has a descriptor. A field that you do not set has its default. This code opens a dialog and deletes a plan only after a confirmation:

<!-- code: with
static void delete_plan(void *plan)
{
    (void)plan;
}
-->
```c
static const emp_dialog_button_t choices[] = {
    {.text = "Cancel", .variant = EMP_BUTTON_OUTLINE},
    {.text = "Delete", .variant = EMP_BUTTON_DANGER},
};

static bool confirm(lv_obj_t *dialog, uint32_t index, void *user_data)
{
    (void)dialog;
    if (index == 1) { /* It is EMP_NO_INDEX for Escape. */
        delete_plan(user_data);
    }
    return true; /* The dialog closes. */
}

static bool ask(lv_obj_t *parent, void *plan)
{
    const emp_dialog_desc_t desc = {
        .title = "Delete the plan?", .text = "You cannot get it back.", .variant = EMP_DIALOG_DANGER,
        .buttons = choices, .button_count = 2, .dismissible = true, .on_select = confirm, .user_data = plan,
    };
    return emp_dialog_create(parent, &desc) != NULL; /* After an error, emp_last_error has the reason. */
}
```

- **Copies:** the component copies the texts and the style of the descriptor. `user_data` and the object behind it belong to the app.
- **Values:** a set function, for example `emp_slider_set_value`, does not call the callback.
- **Delete:** LVGL deletes a component with its parent. A callback can delete its component, the parent or the window. For a dialog, use `emp_dialog_close`.
- **Disable:** `lv_obj_set_state(button, LV_STATE_DISABLED, true)`.
- **Name:** a component without visible text needs `accessible_name`. Empennage stores the name and the role of each component, but it has no screen reader support yet.

## Arrange components

A box is a container for a row, a column or a grid. Its style has the layout. This code makes a row with a text and a button:

<!-- code: in a function -->
```c
static const emp_style_t row = {.flow = EMP_ROW, .items = EMP_CENTER, .justify = EMP_BETWEEN, .gap = 2, .w = EMP_FULL};

lv_obj_t *box = emp_box_create(parent, &(emp_box_desc_t){.style = &row});
if (box == NULL || emp_label_create(box, &(emp_label_desc_t){.text = "Flight plan"}) == NULL ||
    emp_button_create(box, &(emp_button_desc_t){.text = "Open"}) == NULL) {
    /* emp_last_error has the reason. */
}
```

- **Do not use `lv_obj_create` for the layout.** Such a widget has the text color, the space and the border of the LVGL theme. It also scrolls, and it cuts the focus ring of its children. In a dark theme, its texts are almost invisible.
- **Size:** without `w` and `h`, a box has the size of its content.
- **Look:** a box has no background, no space and no border, and its texts have the text color of its parent. A style with `bg`, `pad` and `border` makes a card from it. Set `text_color` together with `bg`.
- **Focus ring:** the ring of a child at the edge is complete, also outside of the box. A child can draw 4 logical pixels outside of the box. A larger shadow needs `pad`.
- **Mouse:** a click goes through a box to the widget behind it. For the block `hover` or `pressed`, call `lv_obj_set_clickable(box, true)`.
- **Scroll:** a box does not scroll. For a box that scrolls, call these functions, and add `pad` of 1 step or more for the focus rings:

<!-- code: in a function -->
```c
static const emp_style_t list = {.flow = EMP_COLUMN, .gap = 2, .pad = 1, .w = EMP_FULL, .h = 50};

lv_obj_t *box = emp_box_create(parent, &(emp_box_desc_t){.style = &list});
if (box != NULL) {
    lv_obj_set_scrollable(box, true);
    lv_obj_set_clickable(box, true);         /* The wheel and a finger also work between two children. */
    lv_obj_set_overflow_visible(box, false); /* The content is visible only in the box. */
}
```

## Keyboard

Tab and Shift+Tab move the focus in the order in which the app created the components. While a dialog is open, Tab stays in the dialog. A plain LVGL widget joins this order with `emp_focus_join`.

A dialog can have a default button: set `.is_default = true` for one of its buttons. Enter then selects this button if no other button has the focus.

| Case | Result |
| --- | --- |
| The dialog opens | The default button has the focus. In a dialog with `EMP_DIALOG_DANGER`, no widget has the focus, thus Space selects nothing. |
| A text input has the focus | Enter selects the default button. If the text input has `on_submit`, only `on_submit` runs. |
| A checkbox, a switch, a slider or a table has the focus, or no widget has it | Enter selects the default button. |
| A different button, a select or a tab has the focus | Enter is for this widget. |
| A plain LVGL widget has the focus | Enter is for this widget. If the widget does not use Enter, give it the role of a similar component with `emp_accessibility_set`, for example `EMP_ROLE_SLIDER`. |
| The default button is disabled or hidden | Enter does not select it. |

Enter selects the default button also in a dialog with `EMP_DIALOG_DANGER`. In such a dialog, use the button that destroys nothing as the default button.

## Change the look of a component

Set `style` in the descriptor, or call `emp_style_apply` later. The style is stronger than the style of the component.

### Colors

The order of the blocks comes before the order of the styles. The hover block of a component is thus stronger than the base block of your style. A style that sets only `.bg` changes the button only while the mouse is not above it:

```c
static const emp_style_t wrong = {.bg = EMP_GREEN_700}; /* The button is blue below the mouse. */
```

Set the color in each block that the component uses:

<!-- code: in a function -->
```c
static const emp_style_t go_button = {
    .bg = EMP_GREEN_700, .text_color = EMP_WHITE,
    .hover = {.bg = EMP_GREEN_700, .bg.mix = 15},
    .pressed = {.bg = EMP_GREEN_700, .bg.mix = 30},
    .disabled = {.bg = EMP_GREEN_700, .bg.opacity = 50},
};

if (emp_button_create(parent, &(emp_button_desc_t){.text = "Go", .style = &go_button}) == NULL) {
    /* emp_last_error has the reason. */
}
```

- The variants `EMP_BUTTON_OUTLINE` and `EMP_BUTTON_GHOST` also set `text_color` in `hover`, `pressed` and `disabled`, and the variant `EMP_BUTTON_SECONDARY` in `disabled`.
- To change the color of all buttons, change the token in the theme: `.tokens.color.primary = EMP_GREEN_700`. All states then follow, because they use `mix`.
- To make a component smaller than 24 by 24 logical pixels, your style must also replace `min_w` and `min_h`.

### Parts of a component

`style` changes the outer widget of a component. The parts inside have their own fields:

| Component | Field | Part |
| --- | --- | --- |
| Checkbox | `box_style` | The box, checked or not |
| Checkbox | `checked_box_style` | The box while it is checked. The check mark has the text color of the box. |
| Switch | `track_style` | The track, on or off |
| Switch | `on_track_style` | The track while the switch is on |
| Switch | `knob_style` | The knob |
| Tabs | `tab_style` | Each tab |
| Tabs | `selected_tab_style` | The selected tab |

This checkbox is green while it is checked:

<!-- code: in a function -->
```c
static const emp_style_t green_box = {
    .bg = EMP_GREEN_700, .text_color = EMP_WHITE,
    .hover = {.bg = EMP_GREEN_700, .bg.mix = 15},
    .pressed = {.bg = EMP_GREEN_700, .bg.mix = 30},
    .disabled = {.bg = EMP_GREEN_700, .bg.opacity = 50},
};

if (emp_checkbox_create(parent, &(emp_checkbox_desc_t){.text = "Ready", .checked_box_style = &green_box}) == NULL) {
    /* emp_last_error has the reason. */
}
```

The rows and the header of a table use the text fields of its `style`. For a slider, use `emp_style_apply_part` as `slider.h` describes.
