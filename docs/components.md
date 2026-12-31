# Add a component

This page is for a developer of Empennage. [using-components.md](using-components.md) describes how an app uses the components.

`emp_button.c` is the pattern for all components. A new component copies its structure and calls the shared parts. Do not write the shared parts again.

Read `empennage/component.h` first: it has the rules that each app sees. `src/component/component_private.h` has the shared parts, and its comments are the contract.

| File | Task |
| --- | --- |
| `emp_component.c` | Checks the parent and the enums of the descriptor, sets `emp_last_error`, makes and deletes the widget and its data, adds callbacks, and prepares a widget that is a part of the component |
| `emp_component_text.c` | Copies texts, shows the visible text, and adds labels for other texts |
| `emp_component_style.c` | Applies the focus ring, the styles of the component and the style of the app. It also shows the focus ring of a child at the edge of a part. |
| `emp_component_focus.c` | Puts the widget into the focus group of its window or its dialog |
| `emp_overlay.c`, `overlay_private.h` | A layer above the UI, for example for a dialog or an open list |
| `emp_component_click.c` | Mouse, touch, Enter and Space |
| `emp_accessibility.c` | Role and name |
| `emp_internal/component_value.h` | The facts that only the MCP server needs |
| `emp_toggle.c`, `toggle_private.h` | Only for a component with the values on and off, which has an indicator and a text: checkbox and switch. Enter has no effect. |
| `emp_table.c`, `emp_table_rows.c`, `emp_table_text.c`, `table_private.h` | Only for the table. See "The table". |
| `emp_select.c`, `emp_select_list.c`, `emp_select_search.c`, `select_private.h` | Only for the select. See "The select". |
| `row_height_private.h` | The largest height of a row in a list that scrolls. The table and the select use it. |
| `component_private.h` | Also has the sizes: `EMP_COMPONENT_HEIGHT_SM`, `EMP_COMPONENT_HEIGHT_MD`, `EMP_COMPONENT_HEIGHT_LG`, `EMP_TARGET_MIN` |

## 1. Describe the component

<!-- code: with
#include "component_private.h"

typedef struct emp_chip_desc {
    const char *text;
    emp_size_t size;
    bool disabled;
    void (*on_click)(lv_obj_t *chip, void *user_data);
    const emp_style_t *style;
    const char *accessible_name;
    void *user_data;
} emp_chip_desc_t;

lv_obj_t *emp_chip_create(lv_obj_t *parent, const emp_chip_desc_t *desc);
emp_result_t emp_chip_set_text(lv_obj_t *chip, const char *text);
-->
```c
typedef struct chip {
    emp_component_t component; /* always the first member */
    void (*on_click)(lv_obj_t *chip, void *user_data);
} chip_t;

static const emp_component_type_t chip_type = {
    .name = "chip",             /* for log messages */
    .role = EMP_ROLE_BUTTON,
    .focusable = true,          /* Tab reaches it, and it shows the focus ring. */
    .needs_name = true,         /* A chip without a text and without accessible_name is a warning in the log. */
    .data_size = sizeof(chip_t),
    .create = lv_obj_create,    /* or the LVGL widget with the behavior that you need, for example lv_slider_create */
};
```

- The address of the type identifies the component. Thus a set function finds out if the app gives it a different widget.
- If the data owns memory, for example copies of texts, add `.release`. It releases only this memory, not the data.
- `emp_component_create` removes the styles of the LVGL theme and turns off scrolling. Turn it on again if the component scrolls.

## 2. Write the styles

Use three constant styles: one for the base, one table for the variants and one table for the sizes.

```c
static const emp_style_t base_style = {
    .name = "chip",
    .flow = EMP_ROW, .items = EMP_CENTER, .justify = EMP_CENTER, .w = EMP_FIT,
    .min_w = EMP_TARGET_MIN, .min_h = EMP_TARGET_MIN,
    .radius = EMP_RADIUS_FULL, .transition = EMP_TRANSITION_COLORS, .bg = EMP_SECONDARY, .text_color = EMP_SECONDARY_FOREGROUND,
    .hover = {.bg = EMP_SECONDARY, .bg.mix = 10},
    .pressed = {.bg = EMP_SECONDARY, .bg.mix = 20},
    .disabled = {.bg = EMP_SECONDARY, .bg.opacity = 50,
                 .text_color = EMP_SECONDARY_FOREGROUND, .text_color.opacity = 50},
};
```

- **Colors:** use only design tokens. A palette color does not follow the theme.
- **Hover and pressed:** use `mix`. All components use the same values, and `theme_contrast` checks them. Add a pair to that test for a new combination.

  | Area | Hover | Pressed |
  | --- | --- | --- |
  | `EMP_PRIMARY`, `EMP_DANGER` | 15 | 30 |
  | `EMP_SECONDARY` | 10 | 20 |
  | `EMP_ACCENT`, for an area that has no color in its default state | 5 | 15 |

- **Disabled:** set the opacity of each color to 50, but keep the text of a filled area. Set the background again, because a disabled widget can have the hover state. Do not use the field `opacity`: LVGL then draws the widget into a separate image first, in each frame that draws it.
- **Transition:** write `.transition = EMP_TRANSITION_COLORS` in the base style of each component. In a test, call `emp_test_run(1000)` after a change of the state, before you read a color.
- **Size:** without `w` and `h`, a widget has the default size of its LVGL class. Use `EMP_FIT` for the size of the content. Each widget that reacts to a click has a minimum of 24 by 24 logical pixels in each size.
- **Focus ring:** do not write it. `emp_component_set_styles` applies `emp_focus_ring` first.
- **Places:** one part of a widget can have `EMP_STYLES_MAX` (16) styles. A component uses four: ring, base, variant and size.
- **Parts of an LVGL widget:** for example, `emp_style_apply_part(slider, LV_PART_KNOB, &knob_style)`. The style of the app applies only to the main part.
- **Other parts:** a part that is a child widget needs its own style field in the descriptor, for example `box_style` in `checkbox.h`. Apply it after all styles of the component. Then an app can change each part.

## 3. Write the create function

<!-- code: with
static const emp_style_t size_styles[EMP_SIZE_COUNT] = {[EMP_SIZE_SM] = {.pad_x = 2}, [EMP_SIZE_LG] = {.pad_x = 4}};
static void click(lv_event_t *event);

static emp_result_t check(const lv_obj_t *parent, const emp_chip_desc_t *desc)
{
    const emp_result_t result = emp_component_check(&chip_type, parent);
    return result == EMP_OK ? emp_component_check_enum(&chip_type, "size", (uint32_t)desc->size, EMP_SIZE_COUNT) : result;
}
-->
```c
static emp_result_t set_up(lv_obj_t *widget, const emp_chip_desc_t *desc)
{
    const emp_style_t *const styles[] = {&base_style, &size_styles[desc->size]};
    chip_t *chip = emp_component_data(widget, &chip_type);
    chip->on_click = desc->on_click;
    emp_result_t result = emp_component_set_styles(widget, &chip_type, styles, 2, desc->style);
    if (result == EMP_OK) {
        result = emp_component_set_text(widget, &chip->component, desc->text);
    }
    return result == EMP_OK ? emp_component_on_click(widget, click, chip) : result;
}

lv_obj_t *emp_chip_create(lv_obj_t *parent, const emp_chip_desc_t *desc)
{
    const emp_chip_desc_t used = desc != NULL ? *desc : (emp_chip_desc_t){0};
    const emp_result_t result = check(parent, &used); /* emp_component_check, then emp_component_check_enum */
    if (result != EMP_OK) {
        return emp_component_fail(result);
    }
    lv_obj_t *widget = emp_component_create(&chip_type, parent);
    if (widget == NULL) {
        return NULL;
    }
    const emp_component_desc_t common = {
        .accessible_name = used.accessible_name,
        .user_data = used.user_data,
        .disabled = used.disabled,
    };
    return emp_component_finish(widget, &common, set_up(widget, &used));
}
```

1. Check the full descriptor before you make a widget. An app sees no change after an error.
2. `set_up` stops at the first error and returns it. `emp_component_finish` then deletes the widget and sets `emp_last_error`.
3. `emp_component_finish` is always the last step. After an error it deletes the widget. The new widget does not get the focus.

If the component has more than one widget:

- LVGL gives the hover state and the pressed state only to the top clickable widget at the mouse. Call `lv_obj_set_clickable(child, false)` for each child, if the component itself reacts. A label is not clickable already.
- To show the states of the component also in its children, for example in the box of a checkbox, call `lv_obj_set_state_trickle(widget, true)`. The children then have the same states, and their own styles can use them. This reaches only the direct children: call it also for a child that has children with states.
- Call `lv_obj_remove_style_all(child)` before you apply a style.
- If only a child must get the focus, set `.focusable = false` and call `emp_component_join_focus(child)` in `set_up`. The Tab key then stops there. `emp_tabs.c` shows this for a list: only the list is in the focus group, and one item copies its focus states.
- An app can delete children with `lv_obj_clean`. If the data keeps a pointer to a child, set it to NULL in an `LV_EVENT_DELETE` callback of the child. `emp_component_text.c` shows how.

## 4. Call the app

```c
static void click(lv_event_t *event)
{
    const chip_t *chip = lv_event_get_user_data(event);
    if (chip->on_click != NULL) {
        /* The app can delete the chip here, thus this is the last step. */
        chip->on_click(lv_event_get_current_target_obj(event), chip->component.user_data);
    }
}
```

- **The call of the app is the last step.** The callback can delete the widget, its parent or its window. After it, do not read the widget or the data. If you must call two callbacks, stop when `lv_obj_send_event` returns `LV_RESULT_INVALID`, or call them from two events.
- Do not call the app in `LV_EVENT_VALUE_CHANGED` of `lv_slider`. LVGL sends this event also while it handles a release, and it then writes into the slider after the callback deleted it. `emp_slider.c` thus draws and moves the slider itself.
- A component with two callbacks, for example `on_change` and `on_commit`, adds one LVGL callback for each of them to the same event. LVGL does not call the second one if the first one deleted the widget.
- A component with a value first changes the value and the appearance, then calls the app.
- A set function changes the value and does not call the app.

## 5. Handle the keys

Space is a character without a release (`empennage/key.h`). SDL3 repeats a key while the user holds it, and `emp_key_is_repeated` tells you about it.

| Key | A held key | Examples |
| --- | --- | --- |
| Space | Ignore the repeat. `emp_component_on_click` does this. | Button, checkbox, switch, tab, select |
| Enter, where it is a click | The platform module sends one click at the release. If you handle `LV_EVENT_KEY` yourself, ignore the repeat. | Button, select, submit of a text input |
| Space in a text input | Use each repeat, because it is text. | Text input |
| Arrow keys, Page Up, Page Down, Home, End | Use each repeat. | Slider, list of a select, table |
| Backspace, Delete, characters | Use each repeat. | Text input |

In a dialog, Enter also selects the default button if the widget with the focus does not use Enter. If your component does not use Enter, add its role to `uses_enter` in `emp_dialog.c`.

`emp_component_on_click` also accepts Enter. If a component must not react to Enter, write its own function for `LV_EVENT_KEY` and `LV_EVENT_CLICKED`, or ignore the events of the keypad device as `emp_toggle.c` does.

The place of a component in the widget tree selects its Tab order. A component in a dialog joins the Tab order of the dialog, and all others join the Tab order of the window, also while a dialog is open. A widget that is not a component, for example an LVGL button, joins it with `emp_focus_join` of `component.h`. If `lv_obj_set_parent` moves a widget to a different window or dialog, it stays in the old Tab order. This is not supported.

### Open something above the UI

A dialog and an open list use an **overlay** (`overlay_private.h`). It is a widget in the top layer of LVGL, and it fills one window. `emp_dialog.c` is the example.

1. `emp_overlay_create(owner)` makes the overlay in the window of the owner. It is not open yet. Apply a style with `.w = EMP_FULL, .h = EMP_FULL`, and add the content as children. A component in the overlay joins its Tab order.
2. `emp_overlay_open` is the last step: the overlay gets the keyboard. Before this step, the app sees no change if there is an error.
3. If the overlay needs Enter also while a different widget or no widget has the focus, call `emp_overlay_take_enter` before `emp_overlay_open`. The overlay then gets `LV_EVENT_KEY`. The widget with the focus gets the key first, thus the overlay must find out if that widget uses Enter. `select_default` in `emp_dialog.c` shows how.
4. The callback `on_dismiss` runs for Escape and for a click beside the content. The overlay does not close itself: the callback closes it.
5. To close the overlay, call `lv_obj_delete`. The focus returns to the widget that had it.

- **Order:** the newest overlay of a window is above all others, and only it gets input. The app can delete the overlays in each order.
- **Owner:** LVGL deletes the overlay together with its owner. If your component keeps a pointer to the overlay, set it to NULL in an `LV_EVENT_DELETE` callback of the overlay.
- **Owner in its own event:** a callback of the owner can open the overlay and delete the owner. The overlay then closes after this event, thus after `.release` of the owner. If the overlay uses the data of your component, delete the overlay in `.release`, as `emp_select.c` does.
- **New callback in an event:** LVGL 9.6.1 reads released memory if a widget gets a new callback and is deleted in the same event of this widget. If your component adds a callback to a widget of the app, do it when no widget handles an event. `end_callbacks` in `emp_overlay.c` shows how.
- **Tab:** LVGL sends no `LV_EVENT_KEY` for Tab. To close an overlay with Tab, put the overlay itself into its Tab order and close it in `LV_EVENT_FOCUSED`. `emp_select_list.c` shows how.
- **Text:** a widget in the top layer does not inherit the text of the screen. Set `.font`, `.text_size`, `.weight` and `.text_color` in the style of the content.
- **Focus ring:** LVGL cuts a child at the edge of its parent. If a component is at the edge of a part without padding, a part of its ring is missing. Call `emp_component_show_child_rings` for this part, as `emp_dialog.c` and `emp_box.c` do. In a gallery page or an app, use a box.
- The inspector uses the system layer of LVGL, thus it is above all overlays. Do not use this layer.

A component does not handle the start of the focus. In a new window, or in a new dialog without a default button, no widget has the focus, and Enter and Space do nothing. A test must thus first give the focus to the component: with `emp_test_key(LV_KEY_NEXT, 0)`, with a click, or with `lv_group_focus_obj`. `docs/modules.md` describes all rules.

## 6. Write the set and get functions

```c
emp_result_t emp_chip_set_text(lv_obj_t *chip, const char *text)
{
    chip_t *data = emp_component_data(chip, &chip_type);
    return data != NULL ? emp_component_set_text(chip, &data->component, text) : emp_component_data_error();
}
```

- A get function returns 0 if `emp_component_data` returns NULL. If the value is an index, it returns `EMP_NO_INDEX`, because 0 is the first item.
- An array in the descriptor has a limit in `limits.h`. `emp_component_check_limit` checks it before a loop uses the number.
- A text of the app can be a part of the old text of the component, for example `emp_text_input_text(input) + 1`. Copy it before you release or change the old text. `emp_component_set_text` and `emp_accessibility_set` do this. `lv_label_set_text` does not.
- If the component has a value, add it to `emp_mcp_value_of` and to `test_tree.c` of the module `mcp`. A coding agent then sees it in the widget tree. If the public header has no get function for a part of the value, add an internal one to `component_value.h`.
- An input for a password must not show its content to a coding agent. `emp_mcp_value_of` must hide the content, because all tools of the MCP server get it there. With `"all": true`, the tree also has the text of each inner label, thus this label must not contain the password. Add a test for both to `test_tree.c`, and then change the warning in `docs/mcp.md`.

## 7. Write the tests

| Test | Copy it from |
| --- | --- |
| Descriptor: defaults, copies, errors, names, style of the app, size | `test_button.c` |
| Input, focus, and a callback that deletes the component, its parent or its window | `test_button_click.c` |
| Golden images | `test_button_images.c` |

- `check_state_table` in `src/component/tests/state_table.h` makes the golden images. Each row is a variant, and the columns are the states and the sizes. You write only the names of the rows and a function that makes one component.
- Do not use a feature that only one renderer has. Add the word `VULKAN` to the `emp_add_test` entry of the golden images. The test then runs on both renderers, and a debug build fails if Vulkan cannot draw a part of the component.
- To hold a key, use `emp_test_hold_text(" ", 5)`.
- Look at both images. The variants must look different. You must see hover and pressed, and a disabled component must be clearly disabled.
- Run the tests with the address sanitizer: `linux-gcc-asan`. It finds a callback that is not the last step.

## 8. Add the component to the gallery

The app in `examples/gallery` shows each component. A new page is one file and one line:

1. `examples/gallery/pages/chip.c` has the constant `gallery_page_chip`: the name, the title, a short text, and the function that adds the content. `pages/button.c` is the pattern. `gallery_add_states` adds one variant with all states and sizes.
2. `PAGE(chip)` in `gallery_pages.inc` adds the page to the navigation and to the tests.
3. Make the golden images for both renderers with `EMP_TEST_UPDATE_IMAGES=1` and `ctest -L gallery`, and look at them. "Update golden images" in `docs/testing.md` describes the driver for the Vulkan images.

- If Enter on the first component of the page opens something above the UI, set `.opens = true`. The tests then also check this image.
- The gallery uses only public headers, because app developers copy its code.
- The mouse and the keyboard focus can be at only one widget. For this reason, the gallery forces the states hover, focus and pressed with `lv_obj_add_state`. A page that cannot do this tells the user how to see the state, for example the page of the table.

## The table

The table is different from the other components, because it must show many rows without new memory:

- **Rows:** only the visible rows have widgets. When the user scrolls, a widget that leaves the visible area gets the content of a row that enters it. The number of widgets depends on the height of the table, not on `row_count`. It can only increase.
- **Cells:** a cell has no widget. A row draws the texts of its cells itself, and the header draws the titles. Thus a scroll causes only draw tasks of LVGL. The inspector and the accessible names do not see the cells and the titles: they see the table and its rows.
- **Columns:** the children of the header have only the position and the width of a column. The rows use them.
- **Texts:** LVGL reads a text until the end of the frame. The table changes its texts only for a scroll, a new size or `emp_table_update`, and never while LVGL draws.
- **Row height:** it follows the font, the theme and the display scale. The height of all rows is 500,000,000 display pixels or less, because LVGL has special values above 536,870,911. If a very large font needs more, the rows are lower. The built-in styles never need this: `EMP_TABLE_ROWS_MAX` rows with 44 logical pixels and a display scale of 8 need 352,000,000.
- **Not supported:** scrolling to the side, widgets in a cell, and a height of `EMP_FIT`.

## The select

- **Rows:** the open list shows 10 items or fewer at the same time, and it has 12 row widgets or fewer. A row that leaves the visible area gets the item that enters it, as in the table. With a widget for each of 10,000 items, a release build needed 15 seconds to make the widgets and 45 seconds for the first frame. With 12 row widgets, the list opens in 2 ms.
- **Texts:** a row has a label of LVGL, which cuts a long text with dots. Thus LVGL allocates memory for the text of a row that enters the visible area. Empennage allocates nothing.
- **Place:** before each frame, the list compares its place with the place of the select, the window and the display scale. Thus it follows a container that scrolls. It is below the select. If it does not fit there and there is more space above, it is above. If both sides have space for less than three rows, it covers the select.
- **Font:** the list copies the font fields of the select before each frame.
- **Choice:** the select gets a choice of the user in `LV_EVENT_READY` with two callbacks. The first one changes the value and closes the list. The second one calls the app. The focus returns while the list closes, and the app can delete the select there. LVGL then does not call the second callback.
