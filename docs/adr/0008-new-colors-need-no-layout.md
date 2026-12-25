# A theme with only new colors needs no layout

## Status

Accepted

## Context

`emp_theme_set` called `lv_obj_report_style_change(NULL)` after each change. In LVGL 9.6.1, this function measures each text again, and its time grows with the square of the number of labels. A change between the light and the dark theme needed 109 ms to 126 ms of CPU time for 1,729 widgets. Ticket #55 has a limit of 50 ms.

## Decision

Empennage compares the old and the new theme in two steps:

1. All design tokens except the colors are equal.
2. Each sheet sets the same LVGL properties as before, with equal values for the layout, the draw size and the layers.

If both are true, `emp_style_draw_all` only draws the windows again. Otherwise `lv_obj_report_style_change(NULL)` refreshes all widgets as before.

After the fast way, a widget gets `LV_EVENT_STYLE_CHANGED` only if a callback of the app waits for this event. `emp_widget_use.c` in the draw module reads the event of a callback from a private LVGL header, and `emp_start` gives the function to the style module.

## Alternatives

- **Refresh all widgets after each change**: the old behavior. Rejected because it is slower than the limit.
- **Compare only the design tokens**: not sufficient. A transparent color can remove a property or change the draw size, for example for a focus ring.
- **A change of LVGL**: rejected by ADR-0003.

## Consequences

- The change needs 4 ms to 7 ms on the computer of the measurement. A theme with a new font, spacing or radius is as slow as before.
- An app that changes its own `lv_style_t` together with the theme must call `lv_obj_report_style_change` itself.
- The style module depends on one more fact from private LVGL headers. It can need a change for a new LVGL version.
- The slow way still crashes if a callback for `LV_EVENT_STYLE_CHANGED` deletes its widget. `docs/styles.md` describes this.
