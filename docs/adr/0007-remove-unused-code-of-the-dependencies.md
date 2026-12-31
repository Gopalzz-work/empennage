# Remove unused code of the dependencies

A program with one button had 4.47 MB. SDL3 was the largest part, although CMake turned off most of its modules. Empennage builds its dependencies with fewer parts, and the same program now has 2.69 MB (Windows x64, MSVC, release build). `tools/size` checks a limit in CI.

| Removed part | How | Cost |
| --- | --- | --- |
| The jump table of SDL3 | The macro `SDL_THREAD_SAFETY_ANALYSIS` | A user cannot replace the SDL3 in a finished app with a newer one. |
| The YUV formats and the fast image conversion of SDL3 | The macro `SDL_LEAN_AND_MEAN` | `SDL_ConvertSurface` and `SDL_BlitSurface` are slower for an app that calls them. |
| The render module of SDL3 (on Linux since #66) | `SDL_RENDER=OFF` | An app cannot use `SDL_Renderer`. |
| The font formats Type 1, CID, PFR, Type 42, Windows FNT, PCF and BDF, and the SDF and SVG renderers of FreeType | `config/emp_freetype_modules.h` | None. `docs/fonts.md` names only TrueType and OpenType files. |

SDL3 and FreeType are optimized for size, because they do not run for each widget in each frame. LVGL and Empennage are optimized for speed.

## Considered Options

- **Keep the jump table.** SDL3 recommends it: a user can then replace an old SDL3. Rejected because the linker keeps each public function of SDL3, and an app that needs this can supply its own SDL3 target.
- **Edit `SDL_dynapi.h`.** SDL3 gives an error if the build defines `SDL_DYNAMIC_API`, and asks for a change of the file. Rejected because a local copy in `EMP_DEPS_DIR` would not have the change. `SDL_THREAD_SAFETY_ANALYSIS` turns off the table with all copies. SDL3 uses it for a check of Clang, and it changes no other code that Empennage uses.
- **Keep the render module on Linux.** Version 1.0 did this, because SDL 3.4.22 can show the image of the software renderer on Wayland only with it. Since #66, own code shows this image (ADR-0014), thus Linux does not need the module.
- **Optimize all code for size.** Rejected because LVGL and the renderer run for each widget, and #37 has a limit for the CPU time.
- **Link-time code generation.** Rejected because the program became larger.

## Consequences

- After an update of SDL3, look at `SDL_dynapi.h` and `SDL_internal.h` again. The size check fails if the macros have no effect any more.
- An app that needs more of SDL3, for example audio, supplies its own SDL3 target. `docs/build.md` describes this.
