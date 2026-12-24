# New callbacks of the style module wait for the end of an event

## Status

Proposed

## Context

LVGL 9.6.1 reads released memory if a widget gets a new callback and is deleted in the same event of this widget. `emp_style_apply` adds callbacks to widgets of the app, and an app can delete the widget in the same event. Empennage does not change LVGL (ADR-0003).

## Decision

If a callback of the widget runs now, `emp_style_callback.c` keeps the new callback in a list. A timer gives it to LVGL before the next frame. At all other times, LVGL gets the callback immediately.

Only private LVGL headers tell if a callback runs. `emp_widget_use.c` in the draw module reads them, because only this module can include private headers. `emp_start` gives the functions to the style module.

## Alternatives

- **Each new callback waits**: this needs no private header. Rejected because a new grid then has no cells until the next frame, also outside of events, and each new widget costs more time.
- **A change of LVGL**: rejected by ADR-0003. TODO(owner): decide if the error goes to the LVGL project as a report.

## Consequences

- One more file depends on private LVGL headers and can need a change for a new LVGL version.
- If the app calls `lv_obj_update_layout` in the same event, the children of a new grid have no cells yet.
- One case can still crash: in one event, the app applies the first style, calls `lv_anim_delete(widget, NULL)` and deletes the widget.
- The overlays and the focus code have their own solutions for the same LVGL error, in `emp_overlay.c` and `emp_focus.c`.
