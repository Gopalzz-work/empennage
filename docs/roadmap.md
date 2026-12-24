# Road map

Date: 2026-12-24. Status: proposal. The maintainer must accept the open decisions at the end.

This road map makes Empennage light, modern, easy to use and ready for industry. It uses the measurements in [size-baseline.md](research/size-baseline.md) and the research in [lightweight-c-ui.md](research/lightweight-c-ui.md), [modern-easy-c-ui.md](research/modern-easy-c-ui.md) and [industry-readiness.md](research/industry-readiness.md).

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
| Documentation for AI agents | LVGL, shadcn/ui | `llms.txt` and one short API file |
| Accessibility in the standard components | GTK 4, Radix | Use the stored roles and names |
| Long support, declared API, safety documents | Qt, LVGL Pro | Support policy, SBOM, fuzz tests, signed releases |

## Budgets

CI checks the program size and the memory of the software renderer. A pull request that breaks one of these budgets fails. CI has no GPU, thus a person measures the other values on the reference computer of #37 before each release.

| Value | Today | 1.0 | 1.1 |
| --- | --- | --- | --- |
| `hello.exe`, Windows x64, Release | 2.69 MB (before phase 1: 4.47 MB) | 2.8 MB | 2.2 MB |
| The same, software renderer only, no font | not measured | measured | 1.8 MB |
| Private memory, software renderer | 8.4 MB | 8.5 MB | 7 MB |
| Private memory, Vulkan renderer | 100 MB, 32 MB of them from Empennage (before: 196 MB) | 100 MB | set after 1.0 |
| CPU for each frame, 1,153 widgets | 3.3 ms to 5.4 ms, with much noise | 4 ms on the reference computer | 3.5 ms |
| CPU for one theme change, only colors, 1,729 widgets | 4 ms to 7 ms (before: 109 ms to 126 ms) | 10 ms | 10 ms |
| CPU time of an idle app | 0 ms | 0 ms | 0 ms |
| Lines of the first example | 50 | 50 | 20 |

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

**State on 2026-12-24:** 1.1 to 1.4 and 1.6 to 1.8 are complete (#48 to #54). 1.5, 1.9 and 1.10 need a person or a device.

Do 1.2, 1.3 and 1.6 before the release. They change the build and the API, and a later change costs the users more.

**Risks**

- SDL3 without its render module cannot show the software renderer on Wayland. Thus only the Windows build leaves it out.
- SDL3 without its jump table: a user cannot replace SDL3 in a finished app. An app that needs this supplies its own SDL3 target.

## Phase 2: version 1.1, the lightest

**Goal:** prove the claim.

| # | Work | Size | Done when |
| --- | --- | --- | --- |
| 2.1 | Public comparison: one form with a list, made with Empennage, Slint, Dear ImGui, Nuklear, raygui, GTK 4 and Qt. Measure size, memory, start time and idle CPU. | L | A script in a separate repo repeats all values, and `docs/comparison.md` shows them, also the bad ones |
| 2.2 | Build options `EMP_RENDERER_VULKAN` and `EMP_RENDERER_SOFTWARE` to leave out one renderer | M | CI builds and tests each combination |
| 2.3 | Font options: Inter with Latin only (318 KB, not 880 KB), full Inter, system font, or no font | M | Image tests pass for each option |
| 2.4 | Replace the 288 KB static image table with memory that grows | S | The table is not in `.bss`, and a steady frame allocates nothing |
| 2.5 | Complete (#55): a theme change with only new colors draws the window again and does not measure the text. [size-baseline.md](research/size-baseline.md#why-a-theme-change-is-slow) has the cause. | M | 50 ms or less for 1,729 widgets |
| 2.6 | Faster start: load Vulkan pipelines and glyphs only when the app needs them, and keep a pipeline cache | M | The time until the first image is not more than that of plain LVGL plus 10 percent |
| 2.7 | Renderer selection for small apps, see decision 2 | M | A small app uses less than 20 MB of private memory by default |

## Phase 3: version 1.2, the easiest

**Goal:** a C developer has a styled window in less than 5 minutes, without help.

| # | Work | Size | Done when |
| --- | --- | --- | --- |
| 3.1 | `emp_app_run`: one call that starts, opens a window, calls a build function, runs and stops | S | The first example has 20 lines or fewer |
| 3.2 | Install rules, a CMake package and a `pkg-config` file. Then a vcpkg port and a Conan recipe. | M | A clean computer builds the example with `find_package(empennage)` |
| 3.3 | Prebuilt libraries for Windows and Linux in each release | M | The first example builds without a build of the dependencies |
| 3.4 | Typed bindings: a component reads and writes a value of the app, on top of the LVGL observer | L | The gallery form has no callback that only copies a value |
| 3.5 | Components, group A: radio group, tooltip, progress, spinner, badge, card, menu, context menu, toast, number input | L | Each one has image tests, keyboard tests and a docs page |
| 3.6 | Text input: many lines, word selection, undo | L | `docs/platforms.md` does not list these limits any more |
| 3.7 | Table: scroll to the side, sort, change of column width | M | Tests with 100,000 rows |
| 3.8 | The gallery in a browser, with the software renderer and Emscripten | M | A public page shows each component and its code |
| 3.9 | `llms.txt`, a one-page API sheet, and a page "From LVGL to Empennage" | S | An AI agent builds a form from the sheet without a compile error |
| 3.10 | Follow the light or dark setting of the system | S | A change of the setting changes the open app |

**Not planned:** a markup language and a visual editor. LVGL Pro has them, and a second one costs more than it gives. The style structs and the theme file reload are our answer. Live reload of C code can come later as an example, not as a part of the library.

## Phase 4: version 1.3, for each user

**Goal:** all people can use an app, in their language. Many public buyers and companies ask for this.

| # | Work | Size | Done when |
| --- | --- | --- | --- |
| 4.1 | Prototype: AccessKit, or our own adapters for UI Automation (Windows) and AT-SPI2 (Linux) | M | An ADR records the choice, with the size of both |
| 4.2 | Screen reader support for all components | L | Narrator, NVDA and Orca read the gallery, and a person confirms it |
| 4.3 | IME input for Chinese, Japanese and Korean, with the text input functions of SDL3 | M | A person writes text with an IME on both systems |
| 4.4 | Text shaping and right-to-left text as an optional module: HarfBuzz and SheenBidi | L | Image tests for Arabic, Hebrew and Hindi. An app without the module does not grow. |
| 4.5 | High contrast theme and text scale of the system | M | A contrast test of WCAG AAA passes |

AccessKit needs Rust to build. HarfBuzz is C++. Both add size. Thus both must stay optional.

## Phase 5: version 2.0, ready for industry

**Goal:** a company can use Empennage in a product for many years.

| # | Work | Size | Done when |
| --- | --- | --- | --- |
| 5.1 | Components, group B: chart, gauge, status light, trend line, tree, split view, docking, date and time, on-screen keyboard | L | A sample control room app uses all of them |
| 5.2 | Charts with live data: 10 lines with 100,000 points each | L | 60 frames per second in the benchmark |
| 5.3 | Support policy: one long-term version, with a written period for security corrections | S | `docs/support.md` and a branch exist |
| 5.4 | API and ABI check between releases | M | CI fails after a change that breaks a minor version |
| 5.5 | MISRA C:2025 report with a list of deviations | L | The report is a part of the release |
| 5.6 | Test evidence: requirements, tests and coverage in one trace table | L | Each release contains the table |
| 5.7 | GPU tests on real AMD, NVIDIA and Intel hardware, and a test of 7 days without a stop | M | The results are in `docs/platforms.md` |
| 5.8 | Kiosk use on Linux without a desktop (KMS/DRM through SDL3) | M | The gallery runs on a Raspberry Pi without X11 or Wayland |

**Functional safety:** do not claim a certificate. Qt Safe Renderer has one, for a small renderer and not for all of Qt. LVGL plans a package for LVGL Safe in January 2027. An app with safety functions must draw them with such a separate part. A certificate for Empennage needs a paying customer first.

## Legal dates: EU Cyber Resilience Act

| Date | Duty |
| --- | --- |
| 11 September 2026 (already applies) | Manufacturers report exploited vulnerabilities: early warning in 24 hours, notification in 72 hours |
| 11 December 2027 | All other duties of manufacturers, and the reporting duty of open-source stewards |

Free open-source software that nobody sells is not in the scope. A company that sells a product with Empennage has the duties, and it asks us for an SBOM and a security contact. If we sell Empennage or paid support, ask a lawyer first. Sources: [Commission, open source](https://digital-strategy.ec.europa.eu/en/policies/cra-open-source), [Commission, reporting](https://digital-strategy.ec.europa.eu/en/policies/cra-reporting).

## Order

```
Phase 1 (1.0) -> Phase 2 (1.1) -> Phase 3 (1.2) -> Phase 4 (1.3) -> Phase 5 (2.0)
                                  3.2, 3.9 can start after 1.6
                                  4.1 can start after 1.0, because it can change the component base
```

Sizes: S is one module and one ticket. M is several modules or a new test method. L needs its own spec and several tickets.

## Rules for each phase

1. A feature that makes the first example larger must be optional.
2. A new dependency needs an ADR with its size and its license.
3. A public number needs a script that repeats it.
4. A component is complete only with image tests, keyboard tests, a role, a name and a docs page.

## Open decisions for the maintainer

1. **The claim.** Recommended: "the lightest complete desktop UI framework", after 2.1 confirms it.
2. **The default renderer.** Today, `EMP_RENDERER_AUTO` selects Vulkan, and a window with one button uses 100 MB, not 8 MB. Recommended: keep Vulkan as the default in 1.0. `docs/benchmark.md` shows the difference to an app developer.
3. **The scope of #1.** The spec excludes text shaping, IME, screen readers, charts, gauges and web. Phases 3 to 5 add them after 1.0. Recommended: keep the 1.0 scope, and write a new spec for each later phase.
4. **SDL3 without its jump table.** SDL3 recommends to keep it. Phase 1 removes it. If you do not agree, delete one line in `cmake/EmpDependencies.cmake`. The program is then approximately 0.5 MB larger.
