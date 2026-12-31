# Own code for shared memory on Wayland

## Status

Accepted

## Context

The software renderer draws each window into an image. On Windows and X11, SDL3 shares this image with the system. On Wayland, SDL 3.4.22 shows it only with its render module and OpenGL. A window with one button then used 43 MB of private memory in a trial, and the first image needed 40 ms or more. The same trial with the shared memory of Wayland (`wl_shm`) used 9 MB and needed 3 ms (#66).

ADR-0001 rejects own Wayland code, because a full driver is the most work. This part is small: SDL3 keeps the windows, their size and the input.

## Decision

`src/platform/emp_wayland_image.c` shows the images of the software renderer on Wayland. SDL3 gives it the connection, the surface and the size of the window.

1. **Two buffers for each window.** A new size makes new buffers. A frame of the same size allocates nothing. A buffer gets only the rows that changed after its last use.
2. **No wait.** If the compositor reads both buffers, the new image waits until the compositor releases one. SDL3 handles this event with its own events, and the module then shows the newest image. A slow compositor does not stop the app.
3. **The library loads while the app runs**, as in SDL3. Thus an app also starts on a computer without Wayland. The build needs only the headers of `libwayland-client`, and SDL3 needs them already.
4. **No render module in SDL3 on Linux.** No other code needs it.
5. **SDL3 is the fallback.** If the compositor has no `wl_shm` with the format `XRGB8888`, the log has one warning, and `SDL_GetWindowSurface` shows the image. This works only if the app supplies an SDL3 with the render module. The Wayland protocol tells each compositor to support this format.

## Alternatives

- **Keep OpenGL**: no new code. Rejected because a small app then needs an OpenGL driver and four times the memory.
- **Three buffers**: an image waits less often. Rejected because a window with 3840 x 2160 pixels needs 32 MB more, and a waiting image appears as soon as the compositor releases a buffer.
- **LVGL draws into the shared memory**: one copy less. Rejected because LVGL then needs both buffers with the same content, and the app would have to wait for the compositor.
- **A change in SDL3**: the best place for this code. Rejected for now because the version of SDL3 is pinned, and a release with the change does not exist.

## Consequences

- After an update of SDL3, run the tests with `.github/run-wayland.sh`. If SDL3 can show an image on Wayland without OpenGL, remove this code.
- The two buffers are shared memory. The private memory of the process does not include them.
- An app that uses `SDL_Renderer` on Linux must supply its own SDL3.
