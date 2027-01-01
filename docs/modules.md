# Modules and their interfaces

This document describes the interfaces between the modules and the reasons for them. The comments in the headers are the contract. `docs/build.md` describes the folders and the build lists.

## Dependencies

| Module | Uses | Public headers | Internal headers |
| --- | --- | --- | --- |
| core | none | `core.h`, `log.h`, `limits.h`, `display.h`, `version.h` | `core.h`, `log.h`, `assert.h`, `memory.h`, `system.h`, `json.h` |
| platform | core | `window.h`, `post.h`, `clipboard.h`, `key.h`, `renderer.h` | `platform.h`, `input.h`, `render_driver.h`, `vulkan_surface.h`, `png_file.h`, `file.h`, `utf8.h`, `local_socket.h`, `thread.h` |
| gpu | core, platform | none | `gpu.h`, `gpu_heap.h`, `gpu_memory.h` |
| text | core | `font.h` | `text.h` |
| draw | core, platform, text, and gpu for the Vulkan renderer | none | `vulkan_driver.h`, `widget_use.h` |
| style | core, text | `style.h`, `tokens.h`, `palette.h`, `motion.h` | `style.h` |
| theme | core, style | `theme.h`, `theme_file.h` | `theme.h` |
| component | core, platform, style | `component.h` and one header for each component | `component_value.h` |
| start | all modules above | `empennage.h` | none |
| devtools | core, platform, style, theme | `devtools.h` | `inspector.h` |
| mcp | core, platform, style, theme, component, devtools | `mcp.h` | `mcp_call.h` |
| testkit | core, platform, component | `testkit.h` | none |

Five points are different from the table in the spec:

- **start** is a new folder. It contains only `emp_start`, `emp_stop` and `empennage.h`.
- **style uses text**, because a style selects a font by family, weight and size.
- **component uses platform**, because the text input needs the clipboard and the Shift key, and a component must add its widget to the focus group of its window. It includes `clipboard.h`, `key.h`, `input.h` and `utf8.h`.
- **devtools uses platform** for the key codes, the files and the input.
- **testkit uses component** for the roles and the names of the widgets.

## Start and stop

Core cannot start the other modules, because it does not know them. Thus `src/start/emp_start.c` has a table with the start and the stop function of each module, and `emp_start` goes through the table:

1. core: LVGL. The calling thread becomes the UI thread.
2. platform: SDL3 and the clock.
3. text: FreeType and the Inter font. With the CMake option `EMP_FONT=none`, `emp_no_font.c` replaces the font, and the app adds one after `emp_start`.
4. renderer: the Vulkan driver, or the software driver. The table entry applies the rule of `emp_config_t`, which `docs/renderers.md` describes. With `EMP_RENDERER_AUTO`, it also gives the function `replace_vulkan` to the platform module with `emp_platform_set_renderer_fallback`. `emp_window_open` calls it if Vulkan cannot show images in the first window. The platform module cannot start a renderer itself, because it does not know the draw module. A build can leave out one of the two drivers, and its pointer in `emp_start.c` is then `NULL`.
5. style: the shared style cache.
6. theme: gives the values of `emp_theme_light` to the style module.

- After the last start function, `emp_start` opens the message queue with `emp_platform_accept_messages`. A failed start handles no messages, thus `emp_post` must not accept one before this point.
- If a start function returns an error, `emp_start` stops the modules that run already and returns the error. A start function that fails releases its own objects.
- `emp_stop` first closes the message queue, then handles the accepted messages, then closes all windows. No widget then exists, and the modules stop in the opposite order.
- A callback runs inside LVGL, SDL3 or a window of the platform module, thus `emp_stop` cannot stop them there. `emp_platform_stop_later` keeps the stop function, and the last `emp_windows_end_callbacks` calls it. The step of the event loop and `emp_window_input` do not use LVGL or a window after this call. `emp_run` and `emp_test_run` then end.
- A module changes only its own start and stop function. The table changes only for a new module.
- The devtools, the MCP server and the testkit are not in the table, because an app can leave them out. An app calls the devtools itself. The testkit calls `emp_start`.

## How the modules work together

**Errors.** A public function that uses the UI calls `emp_check_ui_call` first. A create function of a component returns an LVGL object, thus it reports its error through `emp_error_set`, and the app reads `emp_last_error`. An error of the app gives an error code and a log message. `emp_log_watch` sends each message also to the testkit and, while the MCP server runs, to `emp_mcp_log.c`, which keeps the last messages for the tool `get_log`. A message must not contain a text that the user typed, because a coding agent can read it. A message of the Vulkan validation layers starts with `EMP_VALIDATION_PREFIX`, and a message about a draw task that Vulkan cannot draw starts with `EMP_UNSUPPORTED_PREFIX`. The testkit makes both a failed check. `emp_assert` is only for invariants of Empennage.

**Renderers.** `render_driver.h` is the interface that a renderer supplies. It has two implementations: `emp_software_driver` and `emp_vulkan_driver`. The platform connects each new display to the selected driver. The testkit gets the driver from `emp_platform_renderer` and reads the frames through the same interface. Thus a test does not know its renderer.

**Input.** SDL3 events and testkit events become `emp_input_t` and go to `emp_window_input`. This function has the rules for keys, touch, the mouse wheel and the focus group. Thus a test uses the same path as a user. `emp_input_set_key` makes the event of a key. It has the rules for the commands, for example Ctrl+C, and it refuses a key that a window ignores. The SDL3 code and the testkit call it. A typed character is a number with the UTF-8 bytes of the character, because `lv_textarea` of LVGL reads the key in that form.

**Messages.** `emp_post.c` has the queue, and its first comment gives the reason for the lock. `emp_platform_step` handles only the messages that wait after `handle_events`. Messages that arrive later stay for the next step, thus a chain of messages cannot stop the frames or `emp_quit`. Only a message for an empty queue calls `wake` of `emp_window_system_t`, and `handle_events` does not wait if a message waits already. `wake` is the only way to wake the event loop from a different thread, and `emp_stop` waits until no thread is in it. `wake` uses `SDL_PeepEvents` and not `SDL_PushEvent`. `SDL_PushEvent` calls the event watches and holds a lock during these calls. A thread in `emp_post` would then wait for a message handler in `draw_live_size`, and a handler that waits for this thread would block the app.

**Drag of a window.** While the user moves a window or its edge on Windows, Windows runs its own event loop, and SDL3 does not return to `emp_platform_step`. SDL3 then sends `SDL_EVENT_WINDOW_EXPOSED` with `data1 == 1` from a timer, each 10 ms or more. The event watch `draw_live_size` handles the messages and the timers and draws the windows. It runs inside the window function of SDL3, thus it must not close a window or stop SDL3. It calls `emp_windows_leave_callbacks`, which leaves this work for the end of the step. If a callback closes a window, stops the app or calls `emp_quit`, `emp_sdl_end_drag` sends `WM_CANCELMODE`. The loop of Windows then ends, and the step continues.

**PNG files.** The testkit reads and writes golden images through `png_file.h` of the platform module, because only the platform module calls SDL3. The code is in the library only if `EMP_BUILD_TESTKIT` or `EMP_BUILD_MCP` is on.

**Theme files.** `docs/theme-files.md` describes the format, the limits and the watch. `emp_theme_parse` of the theme module reads a text and uses no system function. The watch in the devtools module looks at the file through `file.h` of the platform module, whose code is in the library only if `EMP_BUILD_DEVTOOLS` or `EMP_RENDERER_VULKAN` is on.

**Inspector.** `docs/inspector.md` describes what a developer sees.

- **Input:** the inspector sees each input event before LVGL with `emp_platform_set_input_filter`. A key reaches a widget only if the window has a focused widget, and a widget that catches the mouse ends the hover state of the widget below it. The filter receives only the start of a press. The app ignores the end of a press that it does not know, thus both have the same receiver.
- **Overlay:** it is on the system layer of the display, above the dialogs. It is updated at `LV_EVENT_REFR_START`, before each frame. The selected widget has one more event callback, because the inspector must forget a deleted widget. The callback goes away with the selection.
- **Source of a value:** `emp_style_describe` writes a mark into the LVGL style of a sheet, reads the widget and restores the value. LVGL sends no event for this. LVGL has no public function that lists the styles of a widget, and only the draw module can use private headers.
- The code in the style module is in the library only if `EMP_BUILD_DEVTOOLS` is on.

**MCP server.** `docs/mcp.md` describes what a developer sees, and ADR-0009 gives the reason for the two parts. The program in `mcp/program` speaks MCP. The module `mcp` in the app has the socket and the tools.

- **Connection:** `message_private.h` has the messages. Each call has its own connection, thus the program finds an app that started again. The code of `local_socket.h` and `thread.h` in the platform module is in the library only if `EMP_BUILD_MCP` is on.
- **Thread:** a thread in `emp_mcp_server.c` waits for the program and gives each call to the UI thread with `emp_post`. After 10 seconds it leaves the call, and the UI thread then releases it.
- **Stop:** `emp_stop` does not know this library, thus `emp_platform_on_stop` keeps a function that ends the thread. It runs after the last message, because no call exists then, and before the windows close. A socket pair cancels the wait of the thread. A signal or a closed socket does not do this on both systems.
- **A call:** `emp_mcp_run` checks the arguments against the table in `emp_mcp_tools.c` and runs the tool on the UI thread. A call must not run in an event of a widget, because a tool can delete widgets.
- **A tool that waits:** a tool must not block the UI thread. It sets `is_waiting` of its answer and returns. A timer in `emp_mcp_server.c` then calls `emp_mcp_run` again with the same arguments every 20 ms, until the tool has an answer. The tool keeps no widget, no text and no other state between two calls, thus the app can delete each widget. `must_end` is true 8 seconds after the thread received the call, thus the answer comes before the thread leaves the call. `emp_mcp_stop` and `emp_stop` release the call.
- **Numbers:** `emp_mcp_widgets.c` gives each widget a number and adds a callback for its deletion. A new widget can have the address of a deleted one, thus the address is not sufficient.
- **Values:** `describe_widget` returns the text of the inspector panel. Thus the developer and the agent see the same values.
- **Short tree:** the result of `get_widget_tree` is one JSON string with one line for each widget. `empennage_mcp` gives the agent the text of the string. A name is in JSON form, thus a line end in it does not start a new line.
- **Search:** `emp_mcp_find_widget` in `emp_mcp_search.c` returns the next widget with a role and a name, in all windows or in one widget. Each tool that looks for a widget must use it. `emp_mcp_read_search` reads the arguments `role` and `name`. A label of LVGL has the role `label`, and its text is its name. It is an inner part, and the search ignores it, if it repeats the name of the component around it, or if it is in a component other than tabs or a dialog.
- **Values of components:** `emp_mcp_value_of` in `emp_mcp_value.c` returns the value of a widget, and `emp_mcp_write_value` writes it. Each tool must use them. The value depends on the component and not on `emp_accessibility_role`, because an app can give a role to its own widgets. `component_value.h` of the component module has the facts that no public header has, for example the number of rows of a table.
- **Input:** `emp_mcp_input.c` sends events with `emp_window_input`, as SDL3 and the testkit do. ADR-0012 has the rules. `emp_mcp_run` refuses each tool of the table `input_tools` if the app does not allow input, thus a new input tool belongs in this table. The platform module tells which window a display has, which widget gets a click at a position, and if the user holds a button now. `emp_component_overlay` tells which dialog or list is in front.
- **Preview:** each widget has one preview style or none. `emp_style_remove` compares only the values of a style, thus it would also remove an equal style of the app. The preview uses `emp_style_remove_named`, which also compares the name.
- **Deleted widgets:** a callback of the app can delete a widget when its style or its layout changes. After each such call, a tool gets the widget again from its number.
- **Parents:** a component reads its own widgets at their places. Thus `create_widget` refuses a parent inside a component, except a button, the panel of a tab and the content of a dialog.
- **Names:** `emp_style_read.c` and the inspector use the same tables in `emp_style_value_text.c`. A new token or keyword needs only one new name.
- **Screenshot:** the inspector becomes hidden for one frame.

**Windowless mode.** The testkit selects it with `emp_platform_set_windowless`. `emp_window_open` then makes a display without a window of the system. The clipboard is in memory.

**Display scale.** Styles, themes and window sizes are in logical pixels. LVGL uses display pixels. The platform calls `emp_display_set_scale` for each new display, also for a scale of 1, and other modules read `emp_display_scale`. The call sets the DPI of LVGL to 160 * scale. LVGL sends `LV_EVENT_RESOLUTION_CHANGED` for a new size and for a new scale. The style module changes the logical pixels of a style into display pixels, and `emp_to_display_pixels` of the platform module changes the size of a window. The text module receives display pixels.

**Styles and themes.** `docs/styles.md` lists the differences from Tailwind CSS. A style contains names of tokens (ADR-0005). The theme module joins a theme with its base themes and gives a full `emp_tokens_t` to `emp_style_set_tokens`. The style module then calculates its LVGL styles again. No other module keeps a color value.

**Focus.** The `focus` block of a style is `LV_STATE_FOCUS_KEY` in LVGL, not `LV_STATE_FOCUSED`. A mouse click on a button then shows no focus ring. A text input calls `lv_obj_set_focus_key` when it gets the focus, because it shows its ring always.

`emp_focus.c` makes the focus start and move as in a web browser. In LVGL 9.6.1 a group always gives the focus to one of its widgets, also if the user did not select it. Thus each focus group has one more object: a disabled screen that no display shows. It has the focus while no widget has it.

| Case | Result |
| --- | --- |
| New window, or new dialog without a default button | No widget has the focus. The first Tab goes to the first widget, and the first Shift+Tab to the last one. |
| A click, or `lv_group_focus_obj` | The widget has the focus, and Tab continues from there. |
| The widget with the focus is deleted or hidden, or a parent is hidden, or a different screen is active | No widget has the focus, and no widget gets a key. Tab continues from the old place. |
| The widget with the focus is disabled | It keeps the focus and gets no key. Tab continues from there. |
| A different group is active, for example the group of a dialog | The old widget shows no focus. It gets the focus and its ring back when the old group returns. |

- An app gets the group with `emp_window_focus_group`. A dialog makes its own group with `emp_focus_group_create`, and `emp_display_set_focus_group` accepts only such a group.
- `lv_group_get_focused` returns the extra object while no widget has the focus, and `lv_group_get_obj_count` counts it. Do not use the focus callback of the group.
- When the app hides a widget, LVGL first gives the focus to the next widget, and `emp_focus.c` takes it away immediately. The next widget thus gets `LV_EVENT_FOCUSED` and then `LV_EVENT_DEFOCUSED`.
- If the app removes the focused widget from its group with `lv_group_remove_obj`, LVGL gives the focus to the previous widget.
- `emp_focus_group_delete` can run in a callback for the focus. LVGL still reads the group after such a callback, thus the platform module releases the group after the current event.

**Overlays.** `emp_overlay.c` in the component module puts a dialog or an open list into the top layer of LVGL for one window. It has the list of all overlays, because LVGL can delete them in each order. Each overlay has its own focus group, and `emp_display_set_focus_group` gives it the keyboard. LVGL sends Escape only to the widget with the focus. Thus the platform sends `LV_EVENT_CANCEL` after Escape to the widget of `emp_display_set_cancel_widget`, also if no widget has the focus. For a dialog with a default button, `emp_display_set_enter_widget` does the same for Enter: the dialog gets `LV_EVENT_KEY` after the widget with the focus. `uses_enter` in `emp_dialog.c` then finds out if that widget uses Enter itself. `docs/components.md` describes the steps for a component.

**Fonts.** `docs/fonts.md` describes the fonts, the cache of glyph images and all limits. LVGL keeps pointers to fonts, thus the text module cannot remove one, and each display scale adds new sizes. If 1024 different fonts or 256 faces exist, `emp_text_font` writes a warning and returns the most similar font. Thus an app that moves between monitors never loses its text. A new font opens only the face of its family and the face of Inter, which has the replacement character. `open_slot` in `emp_text.c` opens the face of a fallback font at the first character that needs it. When an app adds a font file later, the text module changes the existing fonts and calls `lv_obj_report_style_change`. The pointers and the glyph numbers stay valid.

**Driver reset.** `docs/renderers.md` describes the behavior for the user.

1. After an error that makes the content of the GPU objects wrong, `emp_gpu_is_lost` is true, and each function of the frame returns `EMP_ERROR_GPU_LOST`. This is `VK_ERROR_DEVICE_LOST` of each function, and each failed submission: the commands contained new content and new image layouts. The Vulkan objects stay valid until the restart destroys them.
2. The frame ends without a submission. `emp_draw_repair_later` starts a timer of LVGL, because LVGL does not permit a change of its displays while it draws. A new window gets its target from the repair if Vulkan does not run at this time, thus `target` of a display can be NULL.
3. The timer calls `emp_draw_restart`. It destroys all objects of `draw`, calls `emp_gpu_restart`, and makes the objects again. An error starts the timer again with a longer delay. The first try keeps the Vulkan instance, because some Vulkan layers of other programs lose memory with each instance. The later tries make a new one, because the old one can know a GPU that does not exist now. `emp_draw_repair.c` has the numbers.
4. All displays draw a full frame. The other modules see nothing.

If 10 tries fail, `emp_draw_take_final_error` gives the error to `check` of `render_driver.h`. `emp_platform_step` calls this function at the end of each step, and `emp_run` returns the error. If a Vulkan function fails in a frame without a lost device, for example because the memory is full, the frame is `incomplete`, and the timer only draws again.

A lost surface (`VK_ERROR_SURFACE_LOST_KHR`) is no error of the device. `emp_gpu_window.c` makes a new surface and a new swapchain for this window in the next frame. After three lost surfaces one after the other, the restart does it.

## Inside the style module

`style_private.h` declares the functions that the sources share. `emp_style_apply` does these steps:

1. `emp_style_fields.c` checks each field with its table. The table has the name, the kind and the permitted values of each field. A new field in `style_fields.inc` needs a line in this table, and an assertion at the start finds a missing line.
2. `emp_style_shared.c` returns the shared copy of the style. Equal styles have one copy.
3. `emp_style.c` puts the copy at the end of the list of the widget part and makes a **key**: the list, the display scale, the number of width blocks and the inherited text fields.
4. `emp_style_sheet.c` returns the **sheet** for the key. Widgets with equal keys share a sheet. A sheet has one LVGL style for each combination of states.
5. For a new sheet, `emp_style_blocks.c` joins the blocks of all styles in the list, and the writers change the result into LVGL properties: `emp_style_space.c`, `emp_style_look.c`, `emp_style_text.c` and `emp_style_layout.c`.

`emp_style_apply_list` does steps 1 and 2 for each style of a list, and the other steps one time. The components use it for their own styles. While `emp_style.c` changes the LVGL styles of a widget, it turns off the refresh of LVGL, and then it refreshes the widget one time. Without these two rules, LVGL refreshes a new button approximately 40 times.

**A new theme.** `emp_style_set_tokens` calculates all sheets again. If all tokens except the colors are equal, and if each sheet still sets the same properties with the same sizes, `emp_style_draw_all` only draws the windows again. Otherwise `lv_obj_report_style_change` refreshes all widgets. That function is slow in LVGL 9.6.1: each label adds a callback to the display, and each layout mark goes through all of them. After the fast way, a widget gets `LV_EVENT_STYLE_CHANGED` only if a callback of the app waits for it. Only a private header of LVGL has the event of a callback, thus `emp_widget_use.c` reads it. ADR-0008 has the reasons.

The module joins the fields itself, because one LVGL property can need several fields. For example, `hover = {.weight = EMP_WEIGHT_BOLD}` needs the text size of the base block to find the font.

**Cells of a grid.** LVGL reads the cell from the style of each child, and a sheet does not know the position of a child. Thus `emp_grid_place.c` finds the cells after each layout:

1. `emp_layout_watch` adds one event and the lists of columns and rows to a widget that can be a grid. This is the only allocation.
2. LVGL sends `LV_EVENT_LAYOUT_CHANGED` after it calculated a grid. The event finds a cell for each child with the rules of CSS, and it writes only the cells that are different, as local LVGL styles. LVGL then repeats the layout before it draws the frame.
3. The second layout finds the same cells and writes nothing, thus it is the last one.

**Callbacks in an event.** LVGL 9.6.1 reads released memory if a widget gets a new callback and is deleted in the same event of this widget. An app can apply a style and delete the widget in one event. Thus all files of the module add their callbacks with `emp_style_callback_add`. While a callback of the widget runs, `emp_style_callback.c` keeps the new one in a list, and a timer gives it to LVGL before the next frame. Only a private header of LVGL tells if a callback runs, thus `emp_widget_use.c` in the draw module reads it, and `emp_start` connects the two modules. If the app calls `lv_obj_update_layout` in the same event, the children of a new grid have no cells yet.

LVGL 10 has no event after a layout. With this version, the placement runs at the start of each frame. If an app calls `lv_obj_update_layout` before the first frame, the children have no cells yet.

A local LVGL style is stronger than a sheet. For this reason, the sheet writes `col_start` and `row_start` also into an LVGL property of Empennage, and the placement reads that one. A second property remembers the cell that the placement wrote. If the cell of a child is different, the app wrote it, and the placement does not change it. If the container is not a grid after a style change, the event removes the cells.

But a state block of a sheet is stronger than a local style of the default state. Thus a sheet never writes an LVGL property that the placement writes. The tracks of the style are in two more properties of Empennage. The placement copies them into the lists of the container, adds the rows that the children need, and gives the lists to LVGL as local styles. If the app calls `lv_obj_set_grid_dsc_array`, its tracks replace these local styles, and the placement does not change them.

**Transitions.** `emp_write_motion` writes the time and the ease of each block into the sheet. After a new state, `emp_transition.c` compares the old and the new values of 44 LVGL properties. For the time of the change, the widget gets one more LVGL style with the values of the moment, the **overlay**. One LVGL timer changes all overlays. Its period is that of the fastest monitor with a window, and 10 ms in the testkit. At the end, the widget loses its overlay, and without a transition the timer is paused. The memory for a transition stays in a list for the next one.

LVGL has style transitions (`lv_style_transition_dsc_t`), but they are not sufficient. These facts are from the source of LVGL 9.6.1:

- LVGL mixes the raw values. The color of no background is white, thus a dark background that appears would be too light in the middle. A shadow that appears would be too dark, because its default opacity is 100 percent.
- LVGL also mixes numbers that are not lengths, such as `LV_SIZE_CONTENT` or the default of the largest width.
- If the new block has no transition, a transition that runs continues to the old value.
- After a new theme, a transition continues to the color of the old theme.
- One state change can start 32 transitions for the full widget. `EMP_TRANSITION_ALL` has more properties.
- Each property of each change needs new memory.

The old values can come from the LVGL theme, a parent or the app, but LVGL reads values only for the current state. Thus `emp_transition.c` disables the new blocks for a moment and reads the values then. `lv_obj_get_style_prop` also accepts more states in its part argument, because LVGL joins the part and the state with OR. If a later LVGL version changes this, the tests `style_transitions` fail.

Each of these parts has its own file and one connection point:

| Part | Connection point |
| --- | --- |
| Layout | `emp_write_layout` receives the joined values and writes them into `block->style`. LVGL does not copy the arrays of a grid, thus they are members of `emp_sheet_block_t`. |
| States and widths | `emp_style_blocks.c` has three functions. `emp_style_width_blocks` returns the number of width blocks for a display. `emp_style_state_list` returns the combinations of states that need a sheet block. `emp_style_join` joins the blocks for one combination in the order of the spec. After a new window size, `emp_style.c` calls these functions again for each widget. |
| Themes | `emp_style_set_tokens` copies the values and calls `emp_sheet_fill` for each sheet. Then it calls `lv_obj_report_style_change(NULL)` one time. |
| Transitions | `emp_sheet_fill` calls `emp_write_motion`. `change_state` in `emp_style.c` calls `emp_transition_change_state`. |
| Inspector | The table in `emp_style_describe.c` has a line for each final value. A new field needs a line there, and a new name needs one in `emp_style_value_text.c`. |

LVGL has its own order for states: the combination with the highest number is stronger. In LVGL, hover (64) is stronger than the keyboard focus (16), but the spec has the opposite order. A sheet does not have this problem if the list contains each combination of the states that the styles use, because each sheet block has the final values.

After a state change, LVGL refreshes only the draw size of a widget that has a shadow or an outline, but no padding, size or border width. For a widget without its first frame, LVGL possibly refreshes nothing. `emp_style_refresh.c` finds the states that change the layout or the draw size. `emp_sheet_fill` keeps them in the sheet, and `emp_style.c` refreshes the widget for these states only.

## Inside the gpu module

**Memory.** All Vulkan memory comes from `emp_gpu_memory.c`. It allocates blocks of 64 MB, and `gpu_heap.h` divides each block. A larger object gets its own block. Images and buffers share a block if they use the same memory type, and the heap keeps the distance of `bufferImageGranularity` between them. At the stop, a debug build writes each range that was not released to the log and then has a failed assertion.

**Memory types.** `gpu_memory.h` has one rule for each kind of memory: images, buffers that the CPU writes, and buffers that the CPU reads. A GPU that shares its memory with the CPU uses the same rules. It also uses a staging buffer for a texture. A direct write of the CPU into the image is a second code path. Add it only if a measurement shows that the copy is too slow.

**Pipeline cache.** `emp_gpu_pipeline_cache.c` reads the file of `pipeline_cache_file` when the device starts, and writes it when the device stops. Most pipelines do not exist earlier, and a write while the app runs would delay a frame. The file has a header with the driver and a hash of the data, because a driver can crash with damaged data. If you change the header, change the last character of its name. `emp_file_replace` of the platform module writes a second file and renames it. A lost device writes no file, because its pipelines can be the reason of the loss. An error of the cache never stops a start or a frame, thus this file does not use `emp_gpu_check`.

**Order of the work.** The GPU does the work in the order of the calls. `emp_gpu_upload.c` records the work for textures into the active frame. Without an active frame, it uses its own commands, and the GPU gets them before the next frame. For this reason only one frame is active at a time.

**Textures.** Between two functions, a texture with content is always ready for a fragment shader. A pass cannot change the state of a texture, thus `emp_gpu_bind` needs this. Each texture has its own descriptor set from the time of its creation, and a steady frame allocates none. A destroyed texture stays in a list until the GPU completed the last submission that can use it. `emp_gpu_frame_begin`, `emp_gpu_texture_create` and `emp_gpu_texture_destroy` look at this list. An app without a new frame thus keeps this memory until its next frame.

**Windows.** `emp_gpu_window.c` has the surface and the swapchain of a window. The target keeps its own image, and `emp_gpu_frame_end` copies the changed areas to the image that the window shows next. Each image of the swapchain has the content of an older frame, thus it has its own list of areas. `emp_gpu_frame_end` gets the image of the window after the draw commands, thus a hidden window cannot stop the drawing. `emp_window_pixel_size` tells the module if the user can see the window. A fence tells the module when the image is free. No submission waits for an image, because the other windows use the same queue. If the system gives no image, `emp_gpu_target_is_behind` returns true, and a timer in `draw/emp_vulkan_driver.c` calls `emp_gpu_target_show`.

| Limit | Value |
| --- | --- |
| Blocks | 32 |
| Ranges in one block | 1024 |
| Textures | 1024. Small images must share a texture. |
| Staging buffers in use | 64. Uploads up to 1 MB share a buffer, and a larger upload has its own. A large buffer stays for the next 60 submissions, up to 128 MB together, thus a canvas that changes in each frame makes no new buffer. |
| Images of a swapchain | 16 |
| Changed areas of one image of a swapchain | 32. With more areas, the image gets all pixels. |

## Where the code is

The first comment of each file describes its purpose. A change to a declaration in a header is a change of the contract between the modules.

| Subject | Files |
| --- | --- |
| Test app | `testkit`, and in `platform`: `emp_platform.c`, `emp_window.c` and `emp_input.c` for windowless mode, `emp_software_driver.c` for displays without a window |
| Basic styles | `style`, without the files of the next four rows. See "Inside the style module". |
| Layout styles | `style/emp_style_layout.c`, `emp_grid_place.c` |
| Callbacks on widgets of the app | `style/emp_style_callback.c`, `draw/emp_widget_use.c` |
| States and window widths | `style/emp_style_blocks.c` |
| Themes | `theme/emp_theme.c`, `emp_theme_values.c`, `emp_theme_light.c`, `emp_theme_dark.c`, and `emp_style_set_tokens` in `style/emp_style_tokens.c` |
| Transitions | `style/emp_motion.c`, `emp_transition.c`, and `platform/emp_motion_setting.c` |
| Components | `component/emp_<component>*.c` and one header for each component. `emp_component*.c` and `emp_accessibility.c` are the shared parts of all components, `emp_toggle.c` is the shared part of the checkbox and the switch, and `emp_overlay.c` is that of the dialog and the select. `docs/components.md` shows how to add a component. |
| First window | `platform`: `emp_sdl_window.c`, `emp_platform.c`, `emp_software_driver.c`, and `emp_wayland_image.c` for Wayland |
| More windows | `platform/emp_clipboard.c`, `emp_sdl_clipboard.c`, `emp_sdl_monitor.c`, `emp_window.c`, `emp_input.c` |
| Messages | `platform/emp_post.c`, `post_private.h` |
| Keyboard focus | `platform/emp_focus.c`, `focus_private.h`, `emp_input.c` |
| Stop in a callback | `platform/emp_sdl_drag.c`, `emp_window.c`, `emp_platform.c`, `start/emp_start.c` |
| First Vulkan image | `gpu`, `draw/emp_vulkan_driver.c`, `emp_vulkan_load` in `platform/emp_vulkan_surface.c` |
| Pipeline cache | `gpu/emp_gpu_pipeline_cache.c`, `platform/emp_file.c` |
| GPU memory | `gpu/emp_gpu_heap.c`, `emp_gpu_memory.c`, `emp_gpu_memory_type.c`, `emp_gpu_image.c`, `emp_gpu_texture.c`, `emp_gpu_upload.c`, and the texture in `emp_gpu_pass_begin`, `emp_gpu_bind` and `emp_gpu_copy` |
| Boxes | `draw/emp_draw_unit.c`, `emp_draw_batch.c`, `emp_draw_box.c`, `draw/shaders` |
| Images, lines and layers | `draw/emp_draw_image*.c`, `emp_draw_line.c`, `emp_draw_layer.c`, `emp_draw_blur.c`, `emp_draw_texture_pool.c` |
| Fonts | `text` |
| Grayscale text on Vulkan | `draw/emp_draw_text.c`, `emp_glyph_texture.c`, `draw/shaders/glyph.vert`, `glyph.frag` |
| Subpixel text | The files of the row above, `draw/shaders/glyph_subpixel.frag`, `text/emp_glyph.c` and `platform/emp_sdl_pixel_order.c` |
| Vulkan window | `gpu/emp_gpu_window.c`, `gpu/emp_gpu_frame.c`, `platform/emp_vulkan_surface.c` |
| More Vulkan windows | `gpu/emp_gpu_window.c`, `gpu/emp_gpu_queue.c`, the retry timer in `draw/emp_vulkan_driver.c` |
| Fallback and reset | `start/emp_start.c`, `platform/emp_window.c`, `draw/emp_draw_repair.c`, `draw/emp_vulkan_driver.c`, `gpu/emp_gpu_device.c`, `gpu/emp_gpu_window.c` |
| Theme file | `theme/emp_theme_file*.c`, `emp_color_space.c`, `core/emp_json.c`, `devtools/emp_theme_watch.c`, `platform/emp_file.c` |
| MCP server | `mcp`, `style/emp_style_read.c`, `core/emp_json_write.c`, `platform/emp_local_socket.c`, `emp_thread.c`, and `emp_png_encode` in `emp_png_file.c` |
| Inspector | `devtools/emp_inspector*.c`, `style/emp_style_describe.c`, `emp_style_value_text.c`, and the input filter in `platform/emp_input.c` |

## Rules and reasons for changes

- **Subpixel text:** `emp_display_pixel_order` in `vulkan_surface.h` gives the order for the text of a display. The renderer reads it at the start of each frame. `emp_sdl_pixel_order.c` asks the system, and `EMP_INPUT_PIXEL_ORDER` brings a new order to the window. A test can send the same event. `select_format` in `emp_draw_text.c` has the rules for grayscale text. One rule is a contract with the layers: `surface.texture` of a frame is NULL only for the image of the display, which is opaque. Dual-source blending writes the largest of its three alphas, thus an opaque image stays opaque, and no color is larger than its alpha. `emp_gpu_simulate_no_dual_source` starts a GPU without the function for a test.
- **Images in the glyph texture:** the key is font, glyph and format, and each page has one format. A subpixel image has three texels side by side for each pixel. `is_subpixel` of an image can be false for a subpixel key, because a font of LVGL has only grayscale images.
- **Glyph texture:** `docs/renderers.md` lists its limits. A write ends the pass. Thus `emp_draw_unit.c` makes all missing images of a text at the first missing one, and a new text stops the pass one time.
- **Keys:** a plain `lv_textarea` moves its cursor by one for a key of `emp_key_t`. An app that uses one must handle these keys before the class of LVGL does: add an event function with `LV_EVENT_KEY | LV_EVENT_PREPROCESS`, and call `lv_event_stop_processing`.
- **Enter:** LVGL sends the press and the release as two events. A callback can delete, disable or move the widget at the press. `emp_input.c` then sends no click, and the widget gets `LV_EVENT_PRESS_LOST` if it still exists. Do not use `lv_obj_is_in_widget_tree` or `lv_obj_is_valid` to find a deleted widget: they read its memory. Use an `LV_EVENT_DELETE` callback.
- **Text input:** its base is a plain widget and not `lv_textarea`. `emp_text_input_content.c` has the text, the cursor and the selection, and it knows no widget. `emp_text_input_view.c` draws them in one child. A callback of the app holds the block of its text, thus the text stays valid if the callback changes the content or deletes the text input. A timer and not an animation makes the cursor blink, thus an idle window draws two frames in one second while a text input has the focus.
- **First letters:** a select finds an item by the first letters that the user types. `emp_select_search.c` decodes the UTF-8 bytes of the key with `emp_internal/utf8.h`. It has its own table for upper and lower case, only for Latin letters.
- **Window system:** `platform/window_private.h` has `emp_window_system_t`, the part of a window that depends on the system. It has two implementations: `emp_windowless.c` and `emp_sdl_window.c`. `emp_platform_start` selects one. `emp_window.c` and `emp_input.c` work for both.
- **Images on Wayland:** `emp_wayland_image.c` shows the image of the software renderer through shared memory (ADR-0014). `emp_sdl_show_rows` returns false while the compositor reads all buffers. `emp_software_driver.c` then keeps the rows, and the compositor starts `emp_software_show_again` when it releases a buffer. This runs while SDL3 handles its events, thus it must not call a callback of the app.
- **Display scale:** `emp_sdl_monitor.c` follows the monitor of a window. When the scale changes, the display gets `EMP_INPUT_SCALE` first and the new size after it. Thus the app gets `LV_EVENT_RESOLUTION_CHANGED` two times. On Windows, the scale comes from `GetDpiForWindow`, because SDL3 reports a new scale later than Windows changes the size.
- **Touch:** the first finger is the pointer, and the other fingers have no effect. SDL3 sends additional mouse events for a finger and additional touch events for a pen. `emp_sdl_window.c` ignores them.
- **Clipboard:** a paste gets only valid UTF-8 text with line feeds. It can contain more than one line and tabs. The text input makes a space from each of them.
- **Closed windows:** a window closes at the end of the current callback. Until then, its place is not free, and `emp_window_open` can return `EMP_ERROR_LIMIT_REACHED`.
- **Vulkan window:** `emp_start` with the Vulkan renderer returns `EMP_ERROR_NO_VULKAN` if the window system cannot show Vulkan images, for example with the dummy video driver of SDL3. If only one window cannot show them, `emp_window_open` returns `EMP_ERROR_NOT_SUPPORTED`. With `EMP_RENDERER_AUTO`, both cases give the software renderer.
- **Frame rate:** the refresh timer of LVGL draws a window. Its period comes from the frequency of the monitor: 16 ms for 60 Hz, and 4 ms to 33 ms for all others. LVGL has one timer for all animations, and it uses the shortest period of the open windows. The transitions read the same period with `emp_system_frame_period`. An animation that never ends, for example the cursor of a text area, thus wakes the app for each frame. The testkit keeps the 33 ms of LVGL for animations.
- **Objects of the GPU:** each object that a new file in `draw` makes must have a stop function that also works after a failed start, because each step of a restart can fail. Add it to `start_objects` and `stop_objects` in `emp_vulkan_driver.c`. A pipeline is different, see "Pipelines". Keep no Vulkan handle and no `emp_gpu_texture_t` pointer in a widget or in a different module. `draw_reset` compares the images before and after a reset, and `draw_failed_restarts` returns an error from each Vulkan function: add a new function to `src/platform/tests/vulkan_faults.c` and to the list in the test.
- **Pipelines:** a file in `draw` describes each pipeline in a static `emp_draw_pipeline_t`, and `emp_draw_add` makes it at the first item that needs it, also after a reset. Only its stop function is necessary, in `stop_objects`. The pipeline of the boxes is an exception. `start_objects` makes it, because each app needs it and because `EMP_RENDERER_AUTO` can select the software renderer only before the first window is open. After an error, `emp_draw_pipeline_make` does not try again in the same frame, and the renderer draws the frame again. If an item needs more than one step or has a different way to draw, call `emp_draw_pipeline_make` before the first step, as `emp_draw_blur.c` and `emp_draw_text.c` do. `draw_first_use` counts the pipelines.
- **GPU memory:** see "Inside the gpu module".
- **Private parts of LVGL:** only `emp_draw_unit.c`, `emp_draw_image_source.c` and `emp_widget_use.c` depend on parts of LVGL that are private, or that LVGL changed after version 9.6.1. The CI job for the newest LVGL code cannot compile the first two files. LVGL also changed public parts later, for example `LV_EVENT_LAYOUT_CHANGED`, `LV_EVENT_DRAW_TASK_ADDED` and the parameter of `lv_obj_invalidate`. Thus an update of LVGL (examined at its commit `2ab46dd`) also needs changes in `emp_dialog.c`, `emp_slider.c`, `emp_tabs.c`, `emp_backdrop.c`, the gallery and some tests.
- **Draw unit:** `emp_draw_unit.c` only selects the function for a draw task, and changes each letter of a text into an `emp_draw_glyph_t`. It must stay small, because it includes private headers of the LVGL draw units: after version 9.6.1, LVGL removed the draw tasks (LVGL commit 5954240fe4). `emp_draw_image_source.c` uses the private header of the image decoders, and `LV_IMAGE_FLAGS_MODIFIABLE`, which LVGL 10 removed. A new shape gets a function with the arguments of `emp_draw_fill` in `draw_private.h`: the frame, the descriptor, the area and the clip area. The function returns false for a value that the renderer does not support.
- **Layers:** `emp_draw_frame` starts the pass for the layer of a task. A child layer has a texture of `emp_draw_texture_pool.c`, and the image of the display is `texture == NULL` in `emp_draw_surface_t`. LVGL uses positions on the display in all layers. `emp_draw_unit.c` moves the area and the clip area of a task into the image of its layer. A drawing function must move all other positions of a descriptor itself, with `frame->surface.origin`: for example, the points of a line. Test each new draw type in a layer. The colors in a layer are multiplied by their alpha.
- **Order of the items:** `emp_draw_batch.c` has one batch for all pipelines. A new pipeline calls `emp_draw_add` for each item. A different pipeline or texture starts a new batch, thus the order of the items stays correct without a rule for the caller. Each new batch is a draw command. Do not change the order of the items to avoid batches. Add the new draw types to the test `draw_order`, which finds a wrong order.
- **Instance memory:** `emp_gpu_instances` gives a frame 1 MB, and up to 8 MB if the frame needs more. After an error, `emp_draw_batch.c` counts the missing items of all pipelines and writes one error at the end of the frame.
- **Textures in a frame:** the gpu functions for textures work only outside a pass. Call `emp_draw_pass_end` before them and `emp_draw_pass_resume` after them. The image of the pass keeps its content.
- **Tests on Vulkan:** all tests with golden images of a style, a theme, a component or a gallery page run on both renderers. `gallery_keyboard` runs only on the software renderer, because it has no image, and `component_*_images` draw the focus rings on Vulkan. `text_damaged` starts the app many times and is too slow with Vulkan.
- **Theme values:** the lengths in `emp_theme_light.c` are those of Tailwind CSS v4.3. `theme_contrast` checks the colors with the formula of WCAG 2.2. A new color token needs a pair in that test. `emp_theme_light` must set each value, because it completes all other themes. It uses `EMP_ZERO` for 0, thus a reader of `emp_theme_tokens` must handle `EMP_ZERO`.
- **Window background:** `emp_theme_screen.c` has an LVGL theme that gives each screen the background and the text color of the active theme. `emp_start` connects it to the platform with `emp_platform_set_display_setup`. It uses a plain LVGL style, thus an app can replace it with a style, with `lv_obj_remove_style_all` or with its own LVGL theme.
