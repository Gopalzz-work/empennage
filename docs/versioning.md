# Versions and the public API

Empennage uses [Semantic Versioning 2.0.0](https://semver.org/). `empennage/version.h` names the version. It is the only place, and CMake reads it.

```c
#if EMP_VERSION < EMP_VERSION_NUMBER(0, 1, 0)
#error This app needs Empennage 0.1.0 or later.
#endif
```

`emp_version()` returns the version of the library while the app runs.

## The public API

The public API is all names in the headers `<empennage/...>` that are not in a private part of a struct, the CMake targets and the build options of `docs/build.md`. The headers in `emp_internal` are not public, and each version can change them.

| Header | Content |
| --- | --- |
| `box.h` | Box: a container for the layout of other widgets |
| `button.h` | Button |
| `checkbox.h` | Checkbox |
| `clipboard.h` | Clipboard |
| `component.h` | Rules, sizes, roles and names of all components |
| `core.h` | Error codes, configuration, start and stop |
| `devtools.h` | Inspector and theme watch. An app needs the library `empennage::devtools`. |
| `dialog.h` | Dialog |
| `display.h` | Display scale |
| `empennage.h` | All headers of this list, except `devtools.h`, `mcp.h` and `testkit.h` |
| `font.h` | Fonts of the app |
| `key.h` | Key codes |
| `label.h` | Label |
| `limits.h` | Fixed limits |
| `log.h` | Log |
| `mcp.h` | The server for coding agents. An app needs the library `empennage::mcp`. |
| `motion.h` | Reduced motion |
| `palette.h` | Colors of Tailwind CSS |
| `post.h` | Messages from other threads |
| `renderer.h` | Information about the renderer |
| `select.h` | Select |
| `slider.h` | Slider |
| `style.h` | Styles |
| `switch.h` | Switch |
| `table.h` | Table |
| `tabs.h` | Tabs |
| `testkit.h` | Tests of an app. An app needs the library `empennage::testkit`. |
| `text_input.h` | Text input |
| `theme.h` | Themes |
| `theme_file.h` | Theme files |
| `tokens.h` | Design tokens |
| `version.h` | Version |
| `window.h` | Windows and the event loop |

A test checks this table and the start of each public name.

## What a version can change

These rules apply from version 1.0. Before it, each minor version can change the API, and `CHANGELOG.md` names each change.

| Change | Patch, 1.0.x | Minor, 1.x | Major, x.0 |
| --- | --- | --- | --- |
| Correct an error | yes | yes | yes |
| Add a function, a type, a component or a build option | no | yes | yes |
| Add a field to a descriptor, a style or `emp_config_t` | no | yes | yes |
| Add an error code or a value of an enum | no | yes | yes |
| Increase a limit of `limits.h` | no | yes | yes |
| Change the default appearance of a component | no | yes, with a note in the changelog | yes |
| Update LVGL to a later 9.x version | patch versions of LVGL only | yes | yes |
| Update LVGL to version 10 | no | no | yes |
| Remove or rename a public name, or change its meaning | no | no | yes |
| Remove a compiler, a system or a build option | no | no | yes |

- **Source code, not binaries.** Empennage is a static library. A new minor version needs a new build of the app. Do not link an app with a library of a different version than its headers.
- **Old names.** A name that a major version removes is marked as old in a minor version before. The comment and the changelog name the replacement.
- **LVGL is visible.** An app uses LVGL functions directly, thus a change in the API of LVGL also changes the app. For this reason, LVGL 10 needs a new major version.

## How a descriptor can grow

A descriptor is a struct that an app gives to a create function, for example `emp_button_desc_t`. New fields must not change an app that does not know them:

1. The value 0 of each new field keeps the old behavior.
2. A new field comes after the old fields of its struct.
3. The type and the meaning of an old field do not change.

An app must obey two rules:

1. Use designated initializers, for example `{.text = "Save"}`. All other fields are then 0. An initializer without names is not supported.
2. Give a `default` case to a `switch` on a public enum, because a minor version can add values.

## Make a release

1. Change the three numbers in `version.h`, and give the section of this version in `CHANGELOG.md` a title with the version and the date, for example `## 1.1.0 (2027-01-31)`. The section "Unreleased" is version 1.0.0, and "1.1.0 (not released)" is version 1.1.0. The workflow `release.yml` finds the section by the start of its title, `## <version>`. For the first release, also change each text that says "No release exists yet": `CHANGELOG.md`, `README.md`, `SECURITY.md`, `examples/fetch_content/CMakeLists.txt` and `examples/starter/CMakeLists.txt`. The examples then use the tag in `GIT_TAG`. Also change `main` in the address in `examples/starter/AGENTS.md` to the tag.
2. Merge the change, and wait until all jobs on `main` pass.
3. Make the tag `v<version>` on this commit and push it. The workflow `release.yml` makes a draft of the release with the source code, the SBOM, the checksums and the signed build provenance.
4. Read the draft and publish it.

To check a downloaded file, use `gh attestation verify <file> --repo Gopalzz-work/empennage`.
