# Road map

Date: 2026-12-31. The maintainer accepted the claim. On 2026-12-26, the maintainer also accepted the order of the versions. On 2026-12-31, the maintainer asked for two versions, one for 2D and one for 3D. The [open decisions](#open-decisions-for-the-maintainer) are at the end.

This road map has two parts:

1. **The UI framework, versions 1.0 to 2.0.** Empennage becomes a complete framework for desktop apps, as Qt is. It stays light, and it is easy for developers and for coding agents.
2. **The Linux desktop.** A panel, a launcher, a lock screen and settings, made with Empennage. It is a separate project in its own repo.

It uses the measurements in [size-baseline.md](research/size-baseline.md) and the research in [lightweight-c-ui.md](research/lightweight-c-ui.md), [modern-easy-c-ui.md](research/modern-easy-c-ui.md) and [industry-readiness.md](research/industry-readiness.md).

## The versions

| Phase | Version | What an app developer gets | Tickets |
| --- | --- | --- | --- |
| 1 | 1.0 | A tagged release to build on | #37, #39, #40, #41 |
| 2 | 1.1 | Small and fast apps, also on Wayland, and all that a coding agent needs | Spec #63, tickets #64 to #97 |
| 3 | 1.2 | Apps that behave as people expect on a desktop: pop-up windows, right click, shortcuts, menus, file dialogs, icons | Spec #116, tickets #117 to #177 |
| 4 | 1.3 | Apps for each person and each language, with long texts and the frame of a large app | Spec #178, tickets #179 to #211 |
| 5 | 1.4 | Large apps: trees, tables with editors, docking, styled text, printing | Spec #212, tickets #213 to #255 |
| 6 | 1.5 | 2D: a drawing area for boards, plans and maps, and charts with live data | Spec #257, tickets #258 to #287 |
| 7 | 2.0 | 3D: a view for the app's own 3D graphics. No part of a UI framework is missing, and this version has long support. | Spec #288, tickets #289 to #305 |
| | Desktop | A Linux desktop on Wayland, in its own repo | later |

"Later" means that the work gets its spec and its tickets on GitHub before it starts. Details of versions 1.2 and later can still change.

**What changed on 2026-12-31:** Version 1.5 is new. The drawing area, the charts and the circuit board viewer move to it from 2.0. The 3D view stays in 2.0. Known speed tests for 2D and 3D are new (6.6 and 6.7).

**What changed on 2026-12-26:** Version 1.4 is new. Trees and docking move to it from 2.0, and the table columns from 1.2. Long texts move from 1.2 to 1.3. The page for coding agents moves from 1.2 to 1.1. New are the work for coding agents in 1.1, windows and input in 1.2, the drawing area and the 3D view, and the desktop. Three items of 2.0 can come after it, see decision 6.

An item keeps its number when it moves to a different phase, because tickets use the number. Thus phase 2 contains item 3.9. Three old items have two parts now: 5.1a in version 1.4 and 5.1b in version 1.5, and 5.7 and 6.3 with one part in version 1.5 and one in version 2.0.

## The claim that we can prove

"The most lightweight UI in the world" is not possible for Empennage. microui has approximately 1,100 lines of C and draws nothing itself. Empennage includes windows, fonts, styles, components and two renderers.

This claim is possible, but it is not proven:

> **The lightest complete desktop UI framework: modern components, sharp text, keyboard and screen reader support, in one small C library.**

The research found no fair comparison. Clay and Slint publish sizes without a method, and the measured table of Sciter is from 2016. Slint claims less than 300 KiB of RAM for its runtime, thus it is the most important competitor to measure. Thus the first work is a public comparison with a method that each person can repeat. If the comparison does not confirm the claim, we change the claim. Screen reader support comes in phase 4, thus the full claim is not true before version 1.3.

## What the best projects do

| Practice | Project | What Empennage does with it |
| --- | --- | --- |
| Memory that the app or a fixed limit controls | Clay, microui, Nuklear | Keep the rule "no allocation in a steady frame". Publish the memory of each window and each widget. |
| Remove what the app does not use | LVGL, Sokol, FreeType | Build options for renderers, fonts and components |
| Draw only after a visible change | LVGL | Already done. An idle app used 0 ms of CPU time. |
| One demo that shows everything, with its source | Dear ImGui | Put the gallery in a browser, with the code of each example |
| A window in three calls | raylib | A shorter first example |
| State that connects to widgets | LVGL observer, Slint | Typed bindings in the component descriptors |
| Documentation for AI agents | LVGL, shadcn/ui | `llms.txt`, one short API file and a starter app. The MCP server shows an agent the running app. |
| Accessibility in the standard components | GTK 4, Radix | Use the stored roles and names |
| Long support, declared API, safety documents | Qt, LVGL Pro | Support policy, SBOM, fuzz tests, signed releases |

## Budgets

CI checks the program size, and a pull request that breaks this budget fails. CI also checks the memory of a small window with the software renderer (#65). On Windows and on Linux with X11, CI fails above 9 MB. Version 1.1 promises 12 MB or less, and the 7 MB for Windows in the table is a target that CI does not check. CI has no GPU, thus a person measures the other values on the reference computer of #37 before each release.

| Value | Today | 1.0 | 1.1 |
| --- | --- | --- | --- |
| `hello.exe`, Windows x64, Release | 2.69 MB (before phase 1: 4.47 MB) | 2.8 MB | 2.2 MB |
| The same, software renderer only, no font | not measured | measured | 1.8 MB |
| Private memory, software renderer, Windows | 8.4 MB | 8.5 MB | 7 MB |
| The same, Linux with Wayland | 6.5 MB on a computer without a GPU (before #66: 43 MB) | no limit | 12 MB |
| Private memory, Vulkan renderer | 100 MB, 32 MB of them from Empennage (before: 196 MB) | 100 MB | set after 1.0 |
| CPU for each frame, 1,153 widgets | 3.3 ms to 5.4 ms, with much noise | 4 ms on the reference computer | 3.5 ms |
| CPU for one theme change, only colors, 1,729 widgets | 4 ms to 7 ms (before: 109 ms to 126 ms) | 10 ms | 10 ms |
| CPU time of an idle app | 0 ms | 0 ms | 0 ms |
| Time until the first image, Vulkan | 405 ms to 831 ms (plain LVGL: 363 ms to 380 ms) | no limit | that of plain LVGL plus 10 percent |
| Lines of the first example | 50 | 50 | 50, and 20 in version 1.2 |

The values for 1.1 are targets, not results.

## Phase 1: release 1.0 as an honest, small baseline

**Goal:** a tagged version that a company can evaluate.

| # | Work | Size | Done when |
| --- | --- | --- | --- |
| 1.1 | Commit the open documents. Remove `feat/empennage-1.0` from `ci.yml` and `docs/build.md`. | S | `main` is clean and CI passes |
| 1.2 | Remove unused code from the build: size flags, a short FreeType module list, SDL3 without its jump table. ADR-0007 has the details. | M | The example has 2.8 MB or less, and all tests pass on both systems |
| 1.3 | A CI job that measures the program size and compares it with the budget | S | A test change of +100 KB makes the job fail |
| 1.4 | Find the memory of the Vulkan driver and of Empennage. Use a program that only creates a device. | S | `docs/benchmark.md` gives both values |
| 1.5 | #37: name the reference computer and measure on it without other programs | L | 4 ms or less, or an adjusted target |
| 1.6 | API review before the freeze: names, zero defaults, how a descriptor can grow, which headers are public | M | `docs/versioning.md` declares the public API and the SemVer rules |
| 1.7 | `SECURITY.md`, `CONTRIBUTING.md`, an SBOM for each release, and signed build provenance from GitHub | S | The release contains the files, and `gh attestation verify` passes |
| 1.8 | Fuzz tests for the theme file reader, UTF-8 input and font files, with the sanitizers | M | CI runs each one for a fixed time without an error |
| 1.9 | #39 Raspberry Pi and #40 pilot app | L | The acceptance criteria of the tickets |
| 1.10 | #41 release 1.0 | S | The acceptance criteria of the ticket |

**State on 2026-12-30:** 1.1 to 1.4 and 1.6 to 1.8 are complete (#48 to #54). 1.5, 1.9 and 1.10 need a person or a device. For #39, CI already builds and tests Linux ARM64 (#98).

Do 1.2, 1.3 and 1.6 before the release. They change the build and the API, and a later change costs the users more.

**Risks**

- SDL3 without its render module cannot show the software renderer on Wayland. Version 1.0 thus leaves it out only on Windows. Since #66, own code shows the image on Wayland (ADR-0014), and Linux does not need the module.
- SDL3 without its jump table: a user cannot replace SDL3 in a finished app. An app that needs this supplies its own SDL3 target.

## Phase 2: version 1.1, small, fast and ready for coding agents

**Goal:** prove the claim. A coding agent can write an app, run it and test it without the source code of Empennage.

The spec is #63. The MCP server is already on `main` (#59, #60), and this version extends it.

| # | Work | Size | Done when | Tickets |
| --- | --- | --- | --- | --- |
| 2.1 | Public comparison: one form with a list, made with Empennage, Slint, Dear ImGui, Nuklear, raygui, GTK 4 and Qt. Measure size, memory, start time and idle CPU. | L | A script in a separate repo repeats all values, and `docs/comparison.md` shows them, also the bad ones | #76 to #80 |
| 2.2 | Build options `EMP_RENDERER_VULKAN` and `EMP_RENDERER_SOFTWARE` to leave out one renderer | M | CI builds and tests each combination | #67 |
| 2.3 | Font options: Inter with Latin only (243 KB, not 880 KB), full Inter, or no font. The system font comes with 4.8. | M | Image tests pass for the two options with Inter. With no font, an app that adds its own font works. | #68 |
| 2.4 | Replace the 288 KB static image table with memory that grows | S | The table is not in `.bss`, and a steady frame allocates nothing | #69 |
| 2.5 | Complete (#55): a theme change with only new colors draws the window again and does not measure the text. [size-baseline.md](research/size-baseline.md#why-a-theme-change-is-slow) has the cause. | M | 50 ms or less for 1,729 widgets | #55 |
| 2.6 | Faster start: load Vulkan pipelines and fallback fonts only when the app needs them, and keep a pipeline cache | M | The time until the first image is not more than that of plain LVGL plus 10 percent | #71 to #75 |
| 2.7 | Renderer selection for small apps, see decision 2 | M | A small app uses less than 20 MB of private memory with the choice for small apps | #70 |
| 2.8 | Wayland: CI opens windows on it, and the software renderer shows its image through shared memory, not through OpenGL | M | A window with one button uses 12 MB or less of private memory | #64, #66 |
| 2.9 | CI checks the memory of a small window | S | A test change of +2 MB makes the job fail | #65 |
| 2.10 | Easier apps and tests: the testkit without the tests of Empennage, a search for a widget by its role and name, a layout container, a default button in a dialog | M | A test of an app finds a widget that a different file made, and it cannot send input that a real window never gets | #81 to #86 |
| 3.9 | `llms.txt`, a one-page API sheet, a starter app, and a page "From LVGL to Empennage" | L | An AI agent builds a form from the sheet without a failed build | #87 to #89 |
| 2.11 | More tools for an agent in the running app: values, a short widget tree, the log, and a wait for a result. Clicks and keys, if the app allows them (ADR-0012). | L | An agent sees the result of each step without a picture | #90 to #96 |

#97 is the release 1.1.

## Phase 3: version 1.2, real desktop apps

**Goal:** an app behaves as people expect on a desktop. A C developer has a styled window in less than 5 minutes, without help.

| # | Work | Size | Done when |
| --- | --- | --- | --- |
| 3.11 | Mouse and keys: right and middle button, a name for each key, shortcuts, cursor shapes | L | Ctrl+S and a right click reach the app on Windows, X11 and Wayland |
| 3.12 | Windows: full screen and other states, icon, parent and modal windows, monitors, see-through windows, a title bar that the app draws, and real pop-up windows | L | A menu is longer than its window and works with a display scale of 1.5. A second library makes a panel window with the public interface only. |
| 3.13 | Clipboard with pictures and files. Drag and drop in the app, and from other programs into it. | L | Files from a file manager arrive in the app on all three window systems |
| 3.14 | System services: file dialogs, tray icon, notifications, links, work in the background, and D-Bus as an optional library | L | An app that uses none of them does not grow, and an app continues on a system without D-Bus |
| 3.15 | Pictures and icons, see decision 4 | L | The components of today can show an icon, and an app without pictures does not grow |
| 3.16 | Commands: one action with a text, an icon and a shortcut | M | A menu, a button and a shortcut use the same command |
| 3.5 | Components, group A: radio group, tooltip, progress, spinner, badge, card, menu, context menu, toast, number input, toggle and split button, form field | L | Each one has image tests, keyboard tests and a docs page |
| 3.1 | `emp_app_run`: one call that starts, opens a window, calls a build function, runs and stops | S | The first example has 20 lines or fewer |
| 3.4 | Typed bindings: a component reads and writes a value of the app, on top of the LVGL observer | L | A settings form in the gallery has no callback that only copies a value |
| 3.2 | Install rules, a CMake package and a `pkg-config` file. Then a vcpkg port and a Conan recipe. | M | A clean computer builds the example with `find_package(empennage)` |
| 3.3 | Prebuilt libraries for Windows and Linux in each release | M | The first example builds without a build of the dependencies |
| 3.10 | Follow the light or dark setting of the system | S | A change of the setting changes the open app |
| 3.8 | The gallery in a browser, with the software renderer and Emscripten | M | A public page shows each component and its code |
| 3.17 | The tools for coding agents know menus, pop-up windows and commands | M | An agent opens a menu and starts a command, if the app allows input |

3.11 and 3.12 come first, because menus and tooltips need them. 3.8, the vcpkg port and the Conan recipe can come after the release, because nothing waits for them.

**Not planned:** a markup language and a visual editor. LVGL Pro has them, and a second one costs more than it gives. The style structs, the theme file reload and the tools for coding agents are our answer. Live reload of C code comes as an example, not as a part of the library.

## Phase 4: version 1.3, for each person and each language

**Goal:** all people can use an app, in their language. Many public buyers and companies ask for this. An app also gets the usual frame of a large program.

| # | Work | Size | Done when |
| --- | --- | --- | --- |
| 4.1 | Prototype: AccessKit, or our own adapters for UI Automation (Windows) and AT-SPI2 (Linux) | M | An ADR records the choice, with the size of both |
| 4.2 | Screen reader support for all components | L | Narrator, NVDA and Orca read the gallery, and a person who uses a screen reader confirms it |
| 4.3 | IME input for Chinese, Japanese and Korean, with the text input functions of SDL3 | M | A person writes text with an IME on both systems |
| 4.4 | Text shaping and right-to-left text and layout as an optional module: HarfBuzz and SheenBidi | L | Image tests for Arabic, Hebrew, Hindi and Thai. An app without the module does not grow. |
| 4.5 | High contrast theme and text scale of the system | M | A contrast test of WCAG AAA passes, and text at 200 percent cuts nothing |
| 3.6 | Text input: many lines, word selection, undo, find and replace | L | `docs/platforms.md` does not list these limits any more. In a text with 100,000 lines, one letter needs 5 ms or less. |
| 4.6 | The frame of a large app: menu bar, toolbar, status bar, undo for the data of the app, shortcuts that the user can change | L | Each one has image tests, keyboard tests and a docs page. A window stays usable down to a width of 480 logical pixels. |
| 4.7 | More text inputs: password, pattern and check, a select with typing, search field | M | Each one has image tests, keyboard tests and a docs page |
| 4.8 | Fonts of the system and color emoji | L | A character that Inter does not have appears with a font of the system |
| 4.9 | Translated texts, and numbers, dates and times in the form of the user | M | The gallery changes its language while it runs |
| 4.10 | Saved settings, the place of each window, and a question before the user logs out | M | A window opens again at its last size, and never outside of all monitors |

AccessKit needs Rust to build. HarfBuzz is C++. Both add size. Thus both must stay optional.

## Phase 5: version 1.4, large apps

**Goal:** an app with many panels, long lists and large documents. The drawing area, the charts and the 3D view come later.

| # | Work | Size | Done when |
| --- | --- | --- | --- |
| 5.9 | Lists and trees: one data source for lists, trees and tables, rows with their own design, selection of several rows, a property list | L | A list with 1,000,000 rows makes widgets only for the visible rows and a few more |
| 3.7 | Table: scroll to the side, sort, change of column width, edit in a cell | L | Tests with 100,000 rows |
| 5.1a | Components, group B, first part: tree, split view, docking, date and time, on-screen keyboard | L | Each move of a docked panel also works with the keyboard, and 10,000 random moves give no error |
| 5.10 | Tabs for documents, groups that open and close, pages, a side panel, and dialogs with steps or progress | M | Each one has image tests, keyboard tests and a docs page |
| 5.11 | Color picker, font picker, a slider with two handles, and a dial | M | Each one has image tests, keyboard tests and a docs page |
| 5.12 | Text with styles: a label with links, a view, an editor, a view for code, and Markdown | L | A view with 200 pages scrolls at 60 frames per second |
| 5.13 | PDF and printing as an optional library, see decision 5 | L | Three PDF viewers open the test files, and a person printed on a real printer |
| 5.14 | Pen, zoom with two fingers, and drag from the app into another program | M | A person tried a real pen and a real touchpad |
| 5.15 | Save a widget as a picture, and animated pictures | S | An app without animated pictures does not grow |
| 5.16 | The tools for coding agents know trees, docking and documents | S | An agent opens a row of a tree and selects a cell, if the app allows input |

A sample app uses the frame, docking, a tree, a property list, document tabs and printing together.

## Phase 6: version 1.5, 2D drawings and charts

**Goal:** an app can show a drawing with many thousand shapes, and charts with live data. An app such as a circuit board editor, a map or a control room can use Empennage for its complete UI.

| # | Work | Size | Done when |
| --- | --- | --- | --- |
| 6.1 | A drawing area that keeps many thousand shapes in GPU memory: zoom, pan, layers, pictures, text, and a click that finds a shape. Paths and gradients for the widgets of an app. | L | A real circuit board with approximately 38,000 tracks, arcs, vias and pads moves with 16.7 ms or less for 99 of 100 frames on the reference computer. A click finds its shape in 10 ms or less. |
| 5.1b | Components, group B, second part: charts, gauge, status light, trend line | L | 1,000 trend lines in a table stay at 60 frames per second |
| 5.2 | Charts with live data: 10 lines with 100,000 points each | L | 60 frames per second in the benchmark |
| 5.4 | API check between releases, and an ABI check if there is a shared library | M | CI fails after a change that breaks a minor version |
| 5.7a | Tests of the drawings and the charts on real AMD, NVIDIA and Intel hardware, and a live chart for 7 days without a stop | M | The results are in `docs/platforms.md` |
| 6.3a | A test app in its own repo: a circuit board viewer | L | The viewer has no workaround for an error of Empennage |
| 6.6 | Three speed tests that other frameworks know: the 40,000 chips of Qt, a map of Paris next to Vello, and the number of moving shapes at 60 frames per second (the method of MotionMark) | L | A script repeats each value, and the page also shows where Empennage is slower |

The map comes from OpenStreetMap data, because nobody names the license of the usual test file `paris-30k.svg`. The files of all tests stay outside of this repo.

## Phase 7: version 2.0, 3D and the complete framework

**Goal:** no part of a UI framework is missing, and a company can use Empennage in a product for many years. An app such as a CAD program or a simulator brings only its own data, geometry and 3D code.

| # | Work | Size | Done when |
| --- | --- | --- | --- |
| 6.2 | A 3D view: an app shows its own GPU graphics between the widgets, with Vulkan or OpenGL, see decision 8. A view for video and other pictures that the app makes. | L | An app shows one model with its own Vulkan code and one with Open CASCADE, with menus above both |
| 6.7 | Two 3D speed tests: machine parts of NIST (5,000 parts with 10,000,000 triangles, Open CASCADE), and the street of Amazon Bistro (2,832,120 triangles, own Vulkan code) | L | 99 of 100 frames with Empennage need at most 1 ms more than the same frames without it |
| 5.3 | Support policy: one long-term version, with a written period for security corrections | S | `docs/support.md` and a branch exist |
| 5.7b | Tests of the 3D view on real AMD, NVIDIA and Intel hardware, and the complete gallery for 7 days without a stop | M | The results are in `docs/platforms.md` |
| 6.3b | An example with a 3D model, a tree of its parts and a property list | S | The example has less than 400 lines, and CI builds it |
| 6.4 | A guide from Qt to Empennage, and a check of the usual classes of Qt | M | Each class has its replacement in Empennage, or a reason and a library to use |
| 6.5 | Limits for very large apps: 20,000 widgets, 10 windows and 100 panels | M | The test app starts in 1 second or less on the reference computer |

**Not in 2.0:** networking, databases, sound and the decoding of video, because they show nothing and good C libraries exist. Web pages, a ready 3D scene, and macOS, Android and iOS are also not in 2.0.

**After 2.0, see decision 6:**

| # | Work | Size | Done when |
| --- | --- | --- | --- |
| 5.5 | MISRA C:2025 report with a list of deviations | L | The report is a part of the release |
| 5.6 | Test evidence: requirements, tests and coverage in one trace table | L | Each release contains the table |
| 5.8 | Kiosk use on Linux without a desktop (KMS/DRM through SDL3) | M | The gallery runs on a Raspberry Pi without X11 or Wayland |

**Functional safety:** do not claim a certificate. Qt Safe Renderer has one, for a small renderer and not for all of Qt. LVGL plans a package for LVGL Safe in January 2027. An app with safety functions must draw them with such a separate part. A certificate for Empennage needs a paying customer first.

## The Linux desktop

**Goal:** a user logs in to a complete Linux desktop made with Empennage and uses it each day.

The desktop has its own repo, and it uses only the public interface of Empennage. Thus an app developer never builds it. If the desktop needs more, it becomes a ticket for Empennage. See decision 9.

| Stage | Work | Needs | Done when |
| --- | --- | --- | --- |
| First milestone | A panel with a clock and a menu that starts two apps | Version 1.2 | The menu opens outside of the panel and gets clicks. The panel uses less than 12 MB of private memory, and no CPU time while nothing changes. |
| Preview | Launcher, taskbar with workspaces, wallpaper, several monitors, and a session that starts | Version 1.2 | A person used it for one week |
| Desktop 1.0 | Lock screen, login screen, notifications, status icons, quick settings, settings app, password window, dialogs for apps in a sandbox | Version 1.3 and parts of 1.4 | A person used it for one month as the only desktop. Two distributions have packages. |

**Not planned for desktop 1.0:** our own compositor, file manager, terminal, text editor, sound server and network service. The desktop starts programs that exist.

## Legal dates: EU Cyber Resilience Act

| Date | Duty |
| --- | --- |
| 11 September 2026 (already applies) | Manufacturers report exploited vulnerabilities: early warning in 24 hours, notification in 72 hours |
| 11 December 2027 | All other duties of manufacturers, and the reporting duty of open-source stewards |

Free open-source software that nobody sells is not in the scope. A company that sells a product with Empennage has the duties, and it asks us for an SBOM and a security contact. If we sell Empennage or paid support, ask a lawyer first. Sources: [Commission, open source](https://digital-strategy.ec.europa.eu/en/policies/cra-open-source), [Commission, reporting](https://digital-strategy.ec.europa.eu/en/policies/cra-reporting).

## Order

```
Phase 1 (1.0) -> Phase 2 (1.1) -> Phase 3 (1.2) -> Phase 4 (1.3) -> Phase 5 (1.4) -> Phase 6 (1.5) -> Phase 7 (2.0)
                                              \
                                               -> Desktop preview ---------------> Desktop 1.0

3.2 can start now, because 1.6 is complete.
4.1 can start after 1.0, because it can change the component base.
6.1 and 6.2 start with an experiment directly after 1.0. They are the largest risk, and their answers can change the gpu module.
Phase 7 needs little of phase 6: only the guide from Qt, the test of 7 days and the check at the end use its parts.
```

Sizes: S is one module and one ticket. M is several modules or a new test method. L needs several tickets, and it can need its own spec.

## Rules for each phase

1. A feature that makes the first example larger must be optional.
2. A new dependency needs an ADR with its size and its license.
3. A public number needs a script that repeats it.
4. A component is complete only with image tests, keyboard tests, a role, a name and a docs page.
5. A new part works on Windows, X11 and Wayland, with both renderers, or the docs name the limit.
6. From version 1.1, the API sheet and the tools for coding agents know each new part.

## Decided

- **The claim:** "the lightest complete desktop UI framework", after 2.1 confirms it.
- **The order of the versions**, on 2026-12-26. On 2026-12-31, the maintainer asked for one version for 2D and one for 3D.
- **Decision 1, clicks and keys from a coding agent**, on 2026-12-30 (#90): yes, but off until the app allows it. [ADR-0012](adr/0012-agent-input-only-if-the-app-allows-it.md) has the rules.
- **Decision 2, the default renderer for small apps**, on 2026-12-30 (#70): Vulkan stays the default. With it, a window with one button uses 100 MB, not 8 MB. Thus the first example and the starter app name the software renderer in one line, with the reason.
- **One spec for each version.** #1 stays the spec of 1.0. #63, #116, #178, #212, #257 and #288 are the specs of 1.1 to 1.5 and of 2.0. A later version gets its own spec.

## Open decisions for the maintainer

Decisions 1 and 2 are in "Decided". The other decisions keep their numbers.

3. **SDL3 without its jump table.** SDL3 recommends to keep it. Phase 1 removed it (ADR-0007). If you do not agree, delete one line in `cmake/EmpDependencies.cmake`. The program is then approximately 0.5 MB larger.
4. **Icons and pictures** (before 3.15). In a trial on Linux, the SVG reader of LVGL made a program 665 KB larger, and it needs the C++ linker. PNG added 70 KB. Recommended: SVG icons become C data during the build, and PNG is a build option.
5. **Printing** (before 5.13). Recommended: yes, as an optional library that writes a PDF and opens the print dialog of the system.
6. **Three items after 2.0** (before the work on 2.0 starts): the MISRA report, the trace table and the kiosk. Recommended: yes. They show nothing new to a user, and a first customer can start them.
7. **The systems of 2.0** (before the work on 2.0 starts). Recommended: only Windows and Linux. Look at macOS after it, because macOS has no Vulkan of its own.
8. **Vulkan in the public interface** (after the experiment for 6.2). An app needs it to show its own 3D graphics without a slow copy. Empennage can then not change to a different GPU interface without a new major version. Recommended: yes, in one optional header.
9. **The desktop** (before its first ticket). Recommended: the compositor labwc places the windows at first, the desktop has its own repo, and it runs only on Wayland.
