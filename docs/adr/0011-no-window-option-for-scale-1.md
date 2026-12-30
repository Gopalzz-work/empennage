# No window option for a scale of 1

## Status

Accepted

## Context

Empennage opens a window in real pixels. A plain LVGL widget with a fixed size or a bitmap font does not follow the display scale, thus it is too small on a scaled monitor. Ticket #100 asked for an option in `emp_window_desc_t`: a window with a scale of 1 that the system or the renderer enlarges.

## Decision

`emp_window_desc_t` gets no such option now. `docs/display-scale.md` tells an app how its plain widgets follow the scale.

## Alternatives

- **The option**: rejected for now. It needs work on the input, both renderers and Wayland, and the text is less sharp.

## Consequences

- An app with many fixed sizes must change them. On Windows, a hint of SDL3 is a workaround, but the public headers of SDL3 do not name it.
- A later minor version can add the option, because a new field with the value 0 keeps the old behavior.
