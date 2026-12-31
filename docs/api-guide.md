# API guide

All that an app needs from Empennage, on one page. The headers have the full contract: `src/<module>/include/empennage/<name>.h`. A script makes the lists from them:

- A function without a result type returns `emp_result_t`.
- `EMP_SIZE_MD, _SM` means `EMP_SIZE_MD` and `EMP_SIZE_SM`.
- A comment can be shorter than in the header.

## Rules

- Include `<empennage/empennage.h>`. It includes all headers of this page except `testkit.h`, `devtools.h` and `mcp.h`.
- Use designated initializers. A field that you do not set is 0 and has its default.
- `emp_result_t` is `EMP_OK` or an error, and the log has the reason. A create function returns NULL after an error, and `emp_last_error` has the code. The short examples ignore the result with `(void)`, but an app must check it.
- Empennage copies the texts and the styles that it gets. `user_data` belongs to the app.
- Only the thread of `emp_start` calls `emp_` and `lv_` functions. Other threads use `emp_post`.
- Widgets are LVGL 9.6 objects: `lv_obj_delete`, `lv_obj_set_hidden`, `lv_obj_set_state(widget, LV_STATE_DISABLED, true)` and `lv_timer_create` work. Do not call `lv_init` or `lv_timer_handler`.
- Styles use logical pixels, and 1 step is 4 of them. The `lv_` functions use display pixels: see [display-scale.md](display-scale.md).

## Wrong guesses

| Guess | Correct |
| --- | --- |
| A plain `lv_obj` is a row or a card | It has the text color and the border of LVGL, and it cuts the focus ring. Use `emp_box_create`. |
| Ctrl+S reaches the app, because the test passes | A real window sends no shortcut with a letter, except Ctrl+C, X, V and A. It sends F1 to F12. Give each command a button. |
| A right click opens a menu | Only the left button and the wheel work. |
| The first Tab in a dialog goes to the main button | It goes to the first button, which is often "Cancel". Set `.is_default` for the button that Enter selects. |
| A key needs its own function | The focused widget gets `LV_EVENT_KEY`, and `lv_event_get_key` returns the key: `lv_key_t`, `emp_key_t` or a character. |
| `style.h` has the style fields | They are in `style_fields.inc`, and in "Style fields" below. |
| `.bg` also changes the hover color of a button | Set `.hover.bg` and `.pressed.bg` also. The hover block of the component is stronger than your base block. |
| `lv_obj_add_flag` | LVGL 9.6 has one function for each flag, for example `lv_obj_set_clickable`. |

## Start, window and event loop

`emp_run` returns when all windows are closed.

```c
static int run_app(void)
{
    emp_window_t *window = NULL;
    emp_result_t result = emp_start(NULL);
    if (result == EMP_OK) {
        result = emp_window_open(&(emp_window_desc_t){.title = "App", .width = 640, .height = 480}, &window);
    }
    if (result == EMP_OK) {
        lv_obj_t *screen = emp_window_screen(window); /* the parent of the first widgets */
        result = emp_label_create(screen, &(emp_label_desc_t){.text = "Hello"}) != NULL ? emp_run() : emp_last_error();
    }
    (void)emp_stop();
    return result == EMP_OK ? 0 : 1;
}
```

`on_close` returns false to keep the window open. `emp_config_t` selects the renderer. For a small app, use `.renderer = EMP_RENDERER_SOFTWARE`: 8 MB of memory, and not 100 MB as with Vulkan, the default. See [renderers.md](renderers.md#which-renderer-for-which-app).

<!-- list: core.h window.h -->
```text
emp_result_t: EMP_OK, EMP_ERROR_ALREADY_STARTED, EMP_ERROR_NOT_STARTED, EMP_ERROR_OUT_OF_MEMORY, EMP_ERROR_NOT_SUPPORTED,
    EMP_ERROR_INVALID_ARGUMENT, EMP_ERROR_WRONG_THREAD, EMP_ERROR_LIMIT_REACHED, EMP_ERROR_QUEUE_FULL, EMP_ERROR_FILE,
    EMP_ERROR_BAD_FORMAT, EMP_ERROR_SYSTEM, EMP_ERROR_NO_VULKAN, EMP_ERROR_GPU, EMP_ERROR_GPU_LOST
emp_renderer_t: EMP_RENDERER_AUTO, _VULKAN, _SOFTWARE
emp_subpixel_t: EMP_SUBPIXEL_AUTO, _OFF, _RGB, _BGR
emp_config_t {
  emp_renderer_t renderer; emp_subpixel_t subpixel_text;
  bool vulkan_validation; /* Use the Vulkan validation layers */
  const char *pipeline_cache_file; /* A file that keeps the Vulkan pipelines for the next start */
}
emp_start(const emp_config_t *config);
emp_stop(void);
const char *emp_result_text(emp_result_t result);
emp_last_error(void);
emp_present_mode_t: EMP_PRESENT_VSYNC, _LATEST, _IMMEDIATE
emp_window_desc_t {
  const char *title; /* NULL: an empty title */
  int32_t width; /* logical pixels. 0: 800 */
  int32_t height; /* logical pixels. 0: 600 */
  int32_t min_width; /* logical pixels. 0: no limit */
  int32_t min_height; /* logical pixels. 0: no limit */
  bool fixed_size; /* The user cannot change the size */
  emp_present_mode_t present_mode; bool (*on_close)(emp_window_t *window, void *user_data); void *user_data;
  bool borderless; /* The window has no title bar and no frame */
  bool always_on_top; /* The window stays above the usual windows of other programs */
  bool has_position; /* The window opens at x and y: see emp_window_set_position */
  int32_t x, y;
}
typedef struct emp_window emp_window_t;
emp_window_open(const emp_window_desc_t *desc, emp_window_t **window);
emp_window_close(emp_window_t *window);
lv_obj_t *emp_window_screen(const emp_window_t *window);
lv_group_t *emp_window_focus_group(const emp_window_t *window);
emp_window_set_size(emp_window_t *window, int32_t width, int32_t height);
emp_window_set_position(emp_window_t *window, int32_t x, int32_t y);
emp_window_position(const emp_window_t *window, int32_t *x, int32_t *y);
emp_window_set_title(emp_window_t *window, const char *title);
emp_run(void);
emp_quit(void);
```
<!-- end -->

## Components

Each component has the function `lv_obj_t *emp_<component>_create(lv_obj_t *parent, const emp_<component>_desc_t *desc)`. The lists below do not repeat it. Each descriptor also has the fields `const emp_style_t *style`, `const char *accessible_name` and `void *user_data`. A component without a visible text needs `accessible_name`. A set function does not call the callback. An index without a value is `EMP_NO_INDEX`. `emp_focus_join` adds a plain LVGL widget to the Tab order.

<!-- list: component.h -->
```text
Macros: EMP_NO_INDEX
emp_size_t: EMP_SIZE_MD, _SM, _LG
emp_role_t: EMP_ROLE_NONE, _TEXT, _BUTTON, _TEXT_INPUT, _CHECKBOX, _SWITCH, _SLIDER, _SELECT, _TABS, _DIALOG, _TABLE
emp_accessibility_set(lv_obj_t *widget, emp_role_t role, const char *name);
emp_role_t emp_accessibility_role(const lv_obj_t *widget);
const char *emp_accessibility_name(const lv_obj_t *widget);
emp_focus_join(lv_obj_t *widget);
```
<!-- end -->

### Box

<!-- code: in a function -->
```c
static const emp_style_t row = {.flow = EMP_ROW, .items = EMP_CENTER, .gap = 2, .w = EMP_FULL};
lv_obj_t *box = emp_box_create(parent, &(emp_box_desc_t){.style = &row});
(void)emp_label_create(box, &(emp_label_desc_t){.text = "In the row"});
```

A box has the size of its content and does not scroll. [using-components.md](using-components.md#arrange-components) has a box that scrolls.

### Label and button

```c
static void save(lv_obj_t *button, void *user_data)
{
    (void)button;
    (void)emp_label_set_text(user_data, "Saved");
}

static void add_save(lv_obj_t *parent)
{
    lv_obj_t *label = emp_label_create(parent, &(emp_label_desc_t){.text = "Not saved", .variant = EMP_LABEL_MUTED});
    (void)emp_button_create(parent, &(emp_button_desc_t){.text = "Save", .on_click = save, .user_data = label});
}
```

<!-- list: box.h label.h button.h -->
```text
emp_box_desc_t: only the common fields
emp_label_variant_t: EMP_LABEL_BODY, _TITLE, _HEADING, _CAPTION, _MUTED
emp_label_desc_t {
  const char *text; /* UTF-8. NULL: an empty text */
  emp_label_variant_t variant;
}
emp_label_set_text(lv_obj_t *label, const char *text);
emp_button_variant_t: EMP_BUTTON_PRIMARY, _SECONDARY, _OUTLINE, _GHOST, _DANGER
emp_button_desc_t {
  const char *text; /* NULL: no text */
  emp_button_variant_t variant; emp_size_t size; bool disabled; void (*on_click)(lv_obj_t *button, void *user_data);
}
emp_button_set_text(lv_obj_t *button, const char *text);
```
<!-- end -->

### Checkbox and switch

```c
static void set_dark(lv_obj_t *widget, bool on, void *user_data)
{
    (void)widget;
    (void)user_data;
    (void)emp_theme_set(on ? &emp_theme_dark : &emp_theme_light);
}

static void add_choices(lv_obj_t *parent)
{
    (void)emp_checkbox_create(parent, &(emp_checkbox_desc_t){.text = "Send reports", .checked = true});
    (void)emp_switch_create(parent, &(emp_switch_desc_t){.text = "Dark theme", .on_change = set_dark});
}
```

<!-- list: checkbox.h switch.h -->
```text
emp_checkbox_desc_t {
  const char *text; /* the text beside the checkbox. NULL: none */
  emp_size_t size; bool checked, disabled; void (*on_change)(lv_obj_t *checkbox, bool checked, void *user_data);
  const emp_style_t *box_style; /* for the box, checked or not */
  const emp_style_t *checked_box_style; /* for the box while it is checked */
}
emp_checkbox_set_checked(lv_obj_t *checkbox, bool checked);
bool emp_checkbox_is_checked(const lv_obj_t *checkbox);
emp_switch_desc_t {
  const char *text; /* the text beside the switch. NULL: none */
  emp_size_t size; bool on, disabled; void (*on_change)(lv_obj_t *switch_object, bool on, void *user_data);
  const emp_style_t *track_style; /* for the track, on or off */
  const emp_style_t *on_track_style; /* for the track while the switch is on */
  const emp_style_t *knob_style;
}
emp_switch_set_on(lv_obj_t *switch_object, bool on);
bool emp_switch_is_on(const lv_obj_t *switch_object);
```
<!-- end -->

### Slider

<!-- code: in a function -->
```c
(void)emp_slider_create(parent, &(emp_slider_desc_t){.max = 10, .step = 0.5, .value = 4, .accessible_name = "Volume"});
```

<!-- list: slider.h -->
```text
emp_slider_desc_t {
  double min;
  double max; /* If min and max are 0, the range is 0 to 100 */
  double step; /* 0: 1 */
  double value; /* The component uses the nearest step */
  emp_size_t size; bool disabled;
  emp_slider_fn_t on_change; /* each change of the value */
  emp_slider_fn_t on_commit; /* the end of a drag that changed the value, and each change with a key */
}
typedef void (*emp_slider_fn_t)(lv_obj_t *slider, double value, void *user_data);
emp_slider_set_value(lv_obj_t *slider, double value);
double emp_slider_value(const lv_obj_t *slider);
```
<!-- end -->

### Select

<!-- code: in a function -->
```c
static const char *const sizes[] = {"Small", "Large"};
(void)emp_select_create(parent, &(emp_select_desc_t){.items = sizes, .item_count = 2, .placeholder = "Size"});
```

<!-- list: select.h -->
```text
emp_select_desc_t {
  const char *const *items; /* The texts of the items. The component copies them */
  uint32_t item_count; /* EMP_SELECT_ITEMS_MAX or less. 0: the list does not open */
  uint32_t selected; /* the first selected item */
  const char *placeholder; /* If it is set, no item is selected at the start, and the component shows this text */
  emp_size_t size; bool disabled; void (*on_change)(lv_obj_t *select, uint32_t index, void *user_data);
}
emp_select_set_selected(lv_obj_t *select, uint32_t index);
uint32_t emp_select_selected(const lv_obj_t *select);
```
<!-- end -->

### Text input

One line. The text of a callback is valid only during the call.

<!-- code: in a function -->
```c
(void)emp_text_input_create(parent, &(emp_text_input_desc_t){.placeholder = "Name", .max_length = 40});
```

<!-- list: text_input.h -->
```text
emp_text_input_desc_t {
  const char *text; /* the first content. NULL: empty */
  const char *placeholder; /* visible while the content is empty. NULL: none */
  uint32_t max_length; /* characters, not bytes. 0: no limit */
  emp_size_t size;
  bool read_only; /* The user can select and copy the text, but not change it */
  bool error; /* Shows the error state */
  bool disabled; void (*on_change)(lv_obj_t *input, const char *text, void *user_data);
  void (*on_submit)(lv_obj_t *input, const char *text, void *user_data);
}
emp_text_input_set_text(lv_obj_t *input, const char *text);
const char *emp_text_input_text(const lv_obj_t *input);
emp_text_input_set_error(lv_obj_t *input, bool error);
```
<!-- end -->

### Tabs

<!-- code: in a function -->
```c
static const emp_tab_t pages[] = {{.text = "General"}, {.text = "Network"}};
lv_obj_t *tabs = emp_tabs_create(parent, &(emp_tabs_desc_t){.tabs = pages, .tab_count = 2});
(void)emp_label_create(emp_tabs_panel(tabs, 0), &(emp_label_desc_t){.text = "In the first tab"});
```

<!-- list: tabs.h -->
```text
emp_tabs_variant_t: EMP_TABS_UNDERLINE, _PILL
emp_tab_t {
  const char *text;
  bool disabled; /* The user cannot select this tab, and it cannot have the focus */
}
emp_tabs_desc_t {
  const emp_tab_t *tabs;
  uint32_t tab_count; /* up to EMP_TABS_MAX */
  uint32_t selected; /* It must be less than tab_count. It can be a disabled tab */
  emp_tabs_variant_t variant; emp_size_t size; void (*on_change)(lv_obj_t *tabs, uint32_t index, void *user_data);
  const emp_style_t *tab_style; /* for each tab in the tab list */
  const emp_style_t *selected_tab_style; /* for the selected tab. It is stronger than tab_style */
}
lv_obj_t *emp_tabs_panel(const lv_obj_t *tabs, uint32_t index);
emp_tabs_set_selected(lv_obj_t *tabs, uint32_t index);
uint32_t emp_tabs_selected(const lv_obj_t *tabs);
```
<!-- end -->

### Dialog

It opens immediately. `on_select` returns false to keep it open.

```c
static bool answer(lv_obj_t *dialog, uint32_t index, void *user_data)
{
    (void)dialog;
    *(bool *)user_data = index == 1; /* EMP_NO_INDEX for Escape */
    return true;
}

static void ask(lv_obj_t *parent, bool *save_file)
{
    static const emp_dialog_button_t buttons[] = {
        {.text = "Cancel", .variant = EMP_BUTTON_OUTLINE}, {.text = "Save", .is_default = true}};
    (void)emp_dialog_create(parent, &(emp_dialog_desc_t){.title = "Save the file?", .buttons = buttons, .button_count = 2,
                                                         .dismissible = true, .on_select = answer, .user_data = save_file});
}
```

<!-- list: dialog.h -->
```text
emp_dialog_variant_t: EMP_DIALOG_DEFAULT, _DANGER
emp_dialog_button_t {
  const char *text; emp_button_variant_t variant;
  bool is_default; /* Enter selects this button if no other button has the focus */
}
emp_dialog_desc_t {
  const char *title;
  const char *text; /* NULL: none. For other content, use emp_dialog_content */
  const emp_dialog_button_t *buttons;
  uint32_t button_count; /* up to EMP_DIALOG_BUTTONS_MAX */
  emp_dialog_variant_t variant; emp_size_t size;
  bool dismissible; /* Escape and a click beside the dialog close it */
  bool (*on_select)(lv_obj_t *dialog, uint32_t index, void *user_data);
}
lv_obj_t *emp_dialog_content(const lv_obj_t *dialog);
emp_dialog_close(lv_obj_t *dialog);
```
<!-- end -->

### Table

`get_cell` writes the text of one visible cell. Call `emp_table_update` after each change of the data.

<!-- code: with
#include <stdio.h>
-->
```c
static void get_cell(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data)
{
    (void)table;
    (void)user_data;
    (void)snprintf(text, size, "%s %u", column == 0 ? "Name" : "Value", (unsigned)row);
}

static void add_table(lv_obj_t *parent)
{
    static const emp_table_column_t columns[] = {{.title = "Name"}, {.title = "Value", .width = 30, .align = EMP_END}};
    (void)emp_table_create(parent, &(emp_table_desc_t){.columns = columns, .column_count = 2, .row_count = 1000,
                                                       .get_cell = get_cell, .accessible_name = "Values"});
}
```

<!-- list: table.h -->
```text
emp_table_column_t {
  const char *title;
  float width; /* spacing steps, with 3 steps of space at each side of the text */
  emp_align_t align; /* EMP_START, EMP_CENTER or EMP_END. Not set: EMP_START */
}
emp_table_desc_t {
  const emp_table_column_t *columns;
  uint32_t column_count; /* 1 to EMP_TABLE_COLUMNS_MAX */
  uint32_t row_count; /* up to EMP_TABLE_ROWS_MAX */
  emp_size_t size;
  void (*get_cell)(lv_obj_t *table, uint32_t row, uint32_t column, char *text, size_t size, void *user_data);
  void (*on_select)(lv_obj_t *table, uint32_t row, void *user_data);
}
emp_table_update(lv_obj_t *table, uint32_t row_count);
emp_table_set_selected(lv_obj_t *table, uint32_t row);
uint32_t emp_table_selected(const lv_obj_t *table);
```
<!-- end -->

## Styles

<!-- code: in a function -->
```c
static const emp_style_t card = {
    .flow = EMP_COLUMN, .gap = 2, .pad = 4, .w = 80, .radius = EMP_RADIUS_LG,
    .bg = EMP_CARD, .text_color = EMP_CARD_FOREGROUND, .border = 1, .border_color = EMP_BORDER,
    .hover = {.bg = EMP_CARD, .bg.mix = 5}, /* 5 percent of EMP_FOREGROUND in the color */
    .md = {.w = EMP_FRACTION(1, 2)},        /* from a window width of 768 */
};
(void)emp_style_apply(parent, &card);
```

- **Blocks**, from weak to strong: base, `sm`, `md`, `lg`, `hover`, `focus`, `pressed`, `disabled`. The order of the blocks comes before the order of the styles.
- **0 is "not set".** `EMP_ZERO` forces 0. `EMP_TRANSPARENT` and the names with `NONE` force nothing.
- `.bg.opacity = 50` after `.bg` makes the color partly transparent, and `.bg.mix` makes a hover or pressed color.
- [styles.md](styles.md) lists the differences from Tailwind CSS.

### Style fields

`px` is logical pixels. The names for the fields follow after the fields.

<!-- list: style_fields.inc style.h -->
```text
/* Layout of the children */
  emp_flow_t flow;
  emp_align_t justify; /* along the main axis. For a grid: the columns. Not EMP_STRETCH */
  emp_align_t items; /* across the main axis, flex only. EMP_START, EMP_CENTER or EMP_END */
  emp_align_t content; /* the lines of a wrapped flex, or the rows of a grid. Not EMP_STRETCH */
  float gap; /* steps */
  float gap_x; /* steps. It replaces gap between columns */
  float gap_y; /* steps. It replaces gap between rows */
  float cols; /* n columns with equal width, up to EMP_TRACKS_MAX */
  float rows; /* n rows with equal height, up to EMP_TRACKS_MAX */
  float col_tracks[EMP_TRACKS_MAX];
  float row_tracks[EMP_TRACKS_MAX]; /* as col_tracks, for the rows */
/* Place in the layout of the parent */
  float grow; /* the share of the free space in a flex parent */
  float col_start; /* the first column in a grid parent. The first column is 1 */
  float row_start;
  float col_span; /* the number of columns */
  float row_span;
  emp_align_t justify_self; /* the horizontal place in the grid cell, also EMP_STRETCH */
  emp_align_t self; /* the vertical place in the grid cell, also EMP_STRETCH */
  float left; /* steps from the left edge of a parent that has no layout */
  float top; /* steps from the top edge of a parent that has no layout */
  float translate_x; /* steps to the right after the layout */
  float translate_y; /* steps down after the layout */
/* Size. Steps, EMP_FULL, EMP_FIT or EMP_FRACTION(a, b) */
  float w, h, min_w, min_h, max_w, max_h;
/* Space, steps. In one block, pad_t is stronger than pad_y, and pad_y is stronger than pad */
  float pad, pad_x, pad_y, pad_t, pad_r, pad_b, pad_l;
  float margin; /* Margins can be negative */
  float margin_x, margin_y, margin_t, margin_r, margin_b, margin_l;
/* Background, border, outline and effects */
  emp_color_t bg;
  emp_gradient_t gradient; /* from the color "from" to the color "to". It replaces bg */
  emp_color_t from, to; emp_radius_t radius;
  emp_clip_t clip; /* cuts the children at the rounded corners */
  float border; /* px */
  emp_sides_t border_sides; /* as flags. Not set: all sides */
  emp_color_t border_color;
  float outline; /* px. It is outside the widget and uses no space */
  float outline_offset; /* px */
  emp_color_t outline_color; emp_shadow_t shadow; emp_color_t shadow_color;
  float opacity; /* percent, for the widget and its children */
  emp_blur_t backdrop_blur; /* blurs the UI behind the widget */
/* Text. The children inherit these fields */
  emp_font_t font;
  emp_text_size_t text_size; /* the font size and its line height */
  emp_weight_t weight; emp_color_t text_color; emp_text_align_t text_align; emp_leading_t leading;
  emp_tracking_t tracking; emp_decoration_t decoration;
/* Transition: how the widget changes to this block */
  emp_transition_t transition;
  float duration; /* ms. Not set: 150 */
  float delay; /* ms */
  emp_ease_t ease; /* Not set: EMP_EASE_IN_OUT */
Macros: EMP_ZERO, EMP_FRACTION(a, b), EMP_FULL, EMP_FIT, EMP_FR(n)
Values: EMP_WIDTH_SM = 640, EMP_WIDTH_MD = 768, EMP_WIDTH_LG = 1024
emp_flow_t: EMP_FLOW_NONE, EMP_ROW, EMP_ROW_WRAP, EMP_ROW_REVERSE, EMP_COLUMN, EMP_COLUMN_WRAP, EMP_COLUMN_REVERSE,
    EMP_GRID
emp_align_t: EMP_START, EMP_CENTER, EMP_END, EMP_STRETCH, EMP_BETWEEN, EMP_AROUND, EMP_EVENLY
emp_text_align_t: EMP_TEXT_LEFT, _CENTER, _RIGHT
emp_decoration_t: EMP_NO_UNDERLINE, EMP_UNDERLINE, EMP_LINE_THROUGH
emp_gradient_t: EMP_GRADIENT_NONE, _TO_RIGHT, _TO_LEFT, _TO_BOTTOM, _TO_TOP
emp_clip_t: EMP_CLIP_SQUARE, _ROUNDED
emp_sides_t: EMP_SIDE_TOP, EMP_SIDE_RIGHT, EMP_SIDE_BOTTOM, EMP_SIDE_LEFT, EMP_SIDES_ALL, EMP_SIDES_NONE
emp_transition_t: EMP_TRANSITION_NONE, _COLORS, _OPACITY, _ALL
emp_ease_t: EMP_EASE_LINEAR, _IN, _OUT, _IN_OUT
emp_style_apply(lv_obj_t *widget, const emp_style_t *style);
emp_style_apply_part(lv_obj_t *widget, lv_part_t part, const emp_style_t *style);
emp_style_remove(lv_obj_t *widget, const emp_style_t *style);
```
<!-- end -->

### Tokens and colors

The most used tokens:

| Token | Use |
| --- | --- |
| `EMP_BACKGROUND`, `EMP_FOREGROUND` | The window and its text. A window has them already. |
| `EMP_CARD`, `EMP_BORDER` | An area on the window, and the lines between areas |
| `EMP_PRIMARY`, `EMP_DANGER` | The main action, and an action that destroys data |
| `EMP_MUTED_FOREGROUND` | Less important text |
| `EMP_RADIUS_LG`, `EMP_SHADOW_MD` | The corners and the shadow of a card |
| `EMP_TEXT_SM`, `EMP_WEIGHT_MEDIUM` | Small text, and strong text |

The text on an area has the same name with `_FOREGROUND`.

<!-- list: tokens.h palette.h -->
```text
color: EMP_TRANSPARENT, EMP_BLACK, EMP_WHITE, EMP_RGB(value), EMP_BACKGROUND, EMP_FOREGROUND, EMP_CARD,
    EMP_CARD_FOREGROUND, EMP_POPOVER, EMP_POPOVER_FOREGROUND, EMP_PRIMARY, EMP_PRIMARY_FOREGROUND, EMP_SECONDARY,
    EMP_SECONDARY_FOREGROUND, EMP_MUTED, EMP_MUTED_FOREGROUND, EMP_ACCENT, EMP_ACCENT_FOREGROUND, EMP_DANGER,
    EMP_DANGER_FOREGROUND, EMP_BORDER, EMP_INPUT, EMP_RING, EMP_SELECTION, EMP_OVERLAY
radius: EMP_RADIUS_NONE, _XS, _SM, _MD, _LG, _XL, _2XL, _3XL, _4XL, _FULL
shadow: EMP_SHADOW_NONE, _2XS, _XS, _SM, _MD, _LG, _XL, _2XL
text_size: EMP_TEXT_XS, _SM, _BASE, _LG, _XL, _2XL, _3XL, _4XL, _5XL, _6XL, _7XL, _8XL, _9XL
weight: EMP_WEIGHT_THIN, _EXTRALIGHT, _LIGHT, _NORMAL, _MEDIUM, _SEMIBOLD, _BOLD, _EXTRABOLD, _BLACK
leading: EMP_LEADING_NONE, _TIGHT, _SNUG, _NORMAL, _RELAXED, _LOOSE
tracking: EMP_TRACKING_TIGHTER, _TIGHT, _NORMAL, _WIDE, _WIDER, _WIDEST
font: EMP_FONT_SANS, _SERIF, _MONO
blur: EMP_BLUR_NONE, _XS, _SM, _MD, _LG, _XL, _2XL, _3XL
emp_color_resolve(emp_color_t color, lv_color32_t *value);
EMP_<family>_<shade>, for example EMP_BLUE_500
Families: RED, ORANGE, AMBER, YELLOW, LIME, GREEN, EMERALD, TEAL, CYAN, SKY, BLUE, INDIGO, VIOLET, PURPLE, FUCHSIA, PINK,
    ROSE, SLATE, GRAY, ZINC, NEUTRAL, STONE, MAUVE, OLIVE, MIST, TAUPE
Shades: 50, 100, 200, 300, 400, 500, 600, 700, 800, 900, 950
```
<!-- end -->

## Themes, fonts and motion

A theme sets only the values that are different from its base: `{.base = &emp_theme_dark, .tokens.color.primary = EMP_TEAL_400}`. The fields of `.tokens` have the names of the tokens: `.color.card_foreground`, `.spacing`, `.radius.md`, `.text.base.size`, `.text.base.line_height`, `.shadow.md.blur` and `.font.sans`. See [themes.md](themes.md) and [fonts.md](fonts.md).

<!-- list: theme.h theme_file.h font.h motion.h -->
```text
emp_theme_t {
  const char *name; /* For log messages. It can be NULL */
  const struct emp_theme *base; /* Supplies each value that is not set. NULL: emp_theme_light */
  emp_tokens_t tokens;
}
extern const emp_theme_t emp_theme_light;
extern const emp_theme_t emp_theme_dark;
emp_theme_set(const emp_theme_t *theme);
const emp_tokens_t *emp_theme_tokens(void);
emp_theme_error_t {
  uint32_t line; /* The first line is 1 */
  uint32_t column; /* bytes. The first column is 1 */
  char message[128];
}
emp_theme_parse(const char *text, size_t length, emp_theme_t *theme, emp_theme_error_t *error);
emp_font_desc_t {
  const char *family; /* The name that a theme uses, shorter than EMP_FONT_FAMILY_MAX */
  const char *path; /* A TrueType or OpenType file. The path is UTF-8 */
  const void *data; /* The content of such a file */
  size_t size;
  bool fallback; /* The font also supplies characters that a different family does not have */
}
emp_font_add(const emp_font_desc_t *desc);
emp_motion_t: EMP_MOTION_SYSTEM, _FULL, _REDUCED
emp_motion_set(emp_motion_t motion);
```
<!-- end -->

## Threads, log, keys and system

[threads.md](threads.md) has an example for `emp_post`. Set the log function before `emp_start`.

<!-- list: post.h log.h key.h clipboard.h display.h renderer.h version.h limits.h -->
```text
typedef void (*emp_message_fn_t)(void *data);
emp_post(emp_message_fn_t fn, void *data);
emp_log_level_t: EMP_LOG_DEBUG, _INFO, _WARNING, _ERROR
typedef void (*emp_log_fn_t)(emp_log_level_t level, const char *message, void *user_data);
void emp_log_set(emp_log_fn_t fn, void *user_data);
emp_key_t: EMP_KEY_PAGE_UP, EMP_KEY_PAGE_DOWN, EMP_KEY_COPY, EMP_KEY_CUT, EMP_KEY_PASTE, EMP_KEY_SELECT_ALL, EMP_KEY_F1,
    EMP_KEY_F12
emp_modifier_t: EMP_MODIFIER_SHIFT, _CONTROL, _ALT
uint32_t emp_key_modifiers(void);
bool emp_key_is_repeated(void);
emp_clipboard_set_text(const char *text);
emp_clipboard_text(char *buffer, size_t size, size_t *length);
float emp_display_scale(const lv_display_t *display);
emp_renderer_info_t {
  emp_renderer_t renderer; /* EMP_RENDERER_VULKAN, always with a GPU, or EMP_RENDERER_SOFTWARE */
  char device[256]; /* The name of the GPU, or an empty text */
  char driver[256]; /* The name and the version of the GPU driver, or an empty text */
  bool dual_source_blending; /* The GPU can draw subpixel text */
}
emp_renderer_info(emp_renderer_info_t *info);
Macros: EMP_VERSION_MAJOR, EMP_VERSION_MINOR, EMP_VERSION_PATCH, EMP_VERSION_NUMBER(major, minor, patch), EMP_VERSION
int emp_version(void);
Values: EMP_WINDOWS_MAX = 16, EMP_MESSAGES_MAX = 1024, EMP_LOG_MESSAGE_MAX = 512, EMP_TRACKS_MAX = 12,
    EMP_STYLES_MAX = 16, EMP_FONT_FAMILY_MAX = 48, EMP_FONT_FILES_MAX = 32, EMP_THEME_FILE_MAX = 256 * 1024,
    EMP_TABLE_ROWS_MAX = 1000000, EMP_SELECT_ITEMS_MAX = 1000000, EMP_TABLE_COLUMNS_MAX = 256, EMP_TABS_MAX = 256,
    EMP_DIALOG_BUTTONS_MAX = 16, EMP_THEME_BASES_MAX = 16
```
<!-- end -->

## Tests

A test needs the library `empennage::testkit` and no monitor. [testing-apps.md](testing-apps.md) has the build file.

<!-- code: part of examples/app_with_test/test_ui.c -->
```c
    lv_obj_t *label = emp_test_find(emp_test_screen(), EMP_ROLE_TEXT, "Not saved");
    lv_obj_t *button = emp_test_find(emp_test_screen(), EMP_ROLE_BUTTON, "Save");
```

<!-- list: testkit.h -->
```text
emp_test_desc_t {
  emp_config_t config;
  int32_t width; /* logical pixels. 0: 800 */
  int32_t height; /* logical pixels. 0: 600 */
  float scale; /* the display scale. 0: 1 */
  bool reduced_motion; /* The system asks for less motion */
}
void emp_check(bool passed, const char *description);
void emp_check_skip(const char *reason);
int emp_check_exit_code(void);
emp_test_start(const emp_test_desc_t *desc);
emp_test_stop(void);
lv_obj_t *emp_test_screen(void);
emp_test_select_window(emp_window_t *window);
emp_test_resize(int32_t width, int32_t height);
emp_test_set_scale(float scale);
emp_test_run(uint32_t milliseconds);
lv_obj_t *emp_test_find(lv_obj_t *root, emp_role_t role, const char *name);
emp_test_mouse_move(float x, float y);
emp_test_mouse_button(bool pressed);
emp_test_mouse_wheel(float steps);
emp_test_click(lv_obj_t *widget);
emp_test_touch(uint32_t finger, bool pressed, float x, float y);
emp_test_key(uint32_t key, uint32_t modifiers);
emp_test_text(const char *text);
emp_test_hold_text(const char *character, uint32_t repeats);
void emp_check_image(const char *name);
uint32_t emp_test_frame_count(void);
uint64_t emp_test_allocation_count(void);
uint64_t emp_test_own_allocation_count(void);
emp_test_reset_gpu(void);
```
<!-- end -->

## Tools for developers

The libraries are `empennage::devtools` and `empennage::mcp`. `emp_inspector_start(0)` opens the [inspector](inspector.md) with F12. With the [MCP server](mcp.md), a coding agent sees the running app. With `emp_mcp_start_with` and `allow_input`, it can also click and type.

<!-- list: devtools.h mcp.h -->
```text
emp_inspector_start(uint32_t key);
emp_inspector_stop(void);
emp_theme_watch(const char *path);
emp_theme_unwatch(void);
emp_mcp_desc_t {
  const char *name; /* as in emp_mcp_start */
  bool allow_input; /* The agent can click, press keys, type and scroll in the app, as a user */
}
emp_mcp_start(const char *name);
emp_mcp_start_with(const emp_mcp_desc_t *desc);
emp_mcp_stop(void);
```
<!-- end -->

## Build options

Link `empennage::empennage`. The [README](../README.md#add-empennage-to-an-app) has the build file. The value in parentheses is the default in an app.

<!-- list: build_options -->
```text
EMP_DEPS_DIR (empty): Folder with local copies of the dependencies: lvgl, sdl3, freetype, mimalloc, vulkan_headers
EMP_BUILD_TESTKIT (OFF): Build the testkit, for the tests of an app. EMP_BUILD_TESTS also builds it
EMP_BUILD_DEVTOOLS (OFF): Build the devtools module
EMP_BUILD_MCP (OFF): Build the MCP server for coding agents. It needs EMP_BUILD_DEVTOOLS
EMP_RENDERER_VULKAN (ON): Build the Vulkan renderer
EMP_RENDERER_SOFTWARE (ON): Build the software renderer of LVGL
EMP_FONT (full): The font in the library: full (Inter), latin (Inter with Latin characters only) or none
```
<!-- end -->
