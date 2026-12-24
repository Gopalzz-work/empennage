# Industry readiness: what a C UI library needs

Date: 2026-12-24
Question: What do UI toolkits that industry uses provide, and what must a C UI library have before companies accept it?

Marks: VERIFIED = read in the primary source on 2026-12-24. NOT FOUND = no primary source found. "Excerpt" = read in a search result, not in a full fetch.

## 1. Products

### Qt for MCUs and Qt Safe Renderer (QSR)
- QSR 2.2 is a pre-certified runtime. Standards: ISO 26262 ASIL D, IEC 61508 SIL 3, EN 50128 SIL 4, IEC 62304 (as a supporting tool, "fit-for-use"). VERIFIED: https://doc.qt.io/QtSafeRenderer/qtsr-delivery.html and https://www.qt.io/development/qt-framework/functional-safety-and-qt. The certificate is by TUV NORD (SEECERT). Excerpt: https://doc.qt.io/QtSafeRenderer/Qt_SafeRenderer_certificate.pdf
- The product maker still certifies its own product. The certificate covers the runtime and tools.
- Footprint (vendor doc, Qt Quick Ultralite, Qt for MCUs 2.12.3): static RAM 20 KB minimal, 200 KB or more typical; stack 2-12 KB; heap 20 KB; flash 500 KB or more. VERIFIED: https://doc.qt.io/QtForMCUs/qtul-overview.html. No measurement method is given.
- Qt LTS: a new LTS every 2 years; every 4th minor release; 5 years of support from Qt 6.8. VERIFIED: https://www.qt.io/development/qt-framework/qt-lts
- Qt blog reports RAM of 1,719 KB (Qt for MCUs) against 2,164 KB (LVGL), from a Silicon Signals study (March 2026). Vendor-published. Excerpt: https://www.qt.io/blog/qt-for-mcus-vs-lvgl-a-comparative-study-from-design-to-deployment. Test setup NOT FOUND in the excerpt.

### LVGL (LVGL Pro, LVGL Safe)
- LVGL v9.6.0 lifts test coverage to 82%. It adds public and private headers and Kconfig config. Excerpt: https://lvgl.io/blog/release-v9-6
- LVGL Pro: no royalties, no per-unit fees. Product licence: 5-year validity, "Dedicated contact + SLA" in the top tier. VERIFIED: https://lvgl.io/pro/pricing
- LVGL Safe: separate library. Preview 1 Aug 2026; full certification package planned for January 2027; release "Coming Q1 2027". It claims compatibility with IEC 61508, ISO 26262, IEC 62304 and DO-178C. This is a target, not a certificate. VERIFIED: https://lvgl.io/safe. Certificate: NOT FOUND.

### Embedded Wizard
- The community licence (effective 2025-11-18) excludes safety-critical use with IEC 61508, ISO 26262, DO-178C or IEC 62304. VERIFIED: https://www.embedded-wizard.de/legal/ewcl/
- Certificates: NOT FOUND.

### TouchGFX (ST)
- Newest changelog entry read: 4.25.0, released 3 March 2025. It adds an emulated framebuffer for LTDC displays. VERIFIED: https://support.touchgfx.com/docs/miscellaneous/changelog
- ST community reply (2024-03-10): TouchGFX has no safety or quality certification. VERIFIED (community reply, not a product page): https://community.st.com/stm32-mcus-touchgfx-and-gui-33/touchgfx-safety-quality-certification-compliance-129338
- LTS policy: NOT FOUND.

### Crank Storyboard
- Supported OS list: QNX, Zephyr, FreeRTOS, Linux, Android. VERIFIED: https://cranksoftware.com/solutions/operating-systems-compatibility
- Certificates: NOT FOUND on Crank pages. Third-party profiles claim ISO 26262 and IEC 61508; these are not primary.

### Altia
- Altia Safety Monitor has ISO 26262:2018 tool qualification from UL Solutions, up to ASIL B (press release, 3 Feb 2026). VERIFIED: https://altia.com/2026/02/03/altia-announces-iso-26262-tool-qualification-from-ul-solutions-strengthening-safety-critical-automotive-development/
- Altia sells "full C source code for simplified certification". VERIFIED (marketing): https://altia.com/functional-safety
- LTS policy: NOT FOUND.

### Slint
- Royalty-free licence covers desktop, mobile and web. Embedded systems need a paid plan or GPLv3. Plans include 1,000 to 5,000 embedded devices a year. "Standard Support" is an add-on per developer per month. VERIFIED: https://slint.dev/pricing
- NLnet funded "Slint FuSa certification" to make Slint meet certification requirements. This is a project goal, not a certificate. VERIFIED: https://nlnet.nl/project/Slint-FuSa-certification/
- Product LTS policy: NOT FOUND. The docs state only that Linux support follows the latest distribution LTS. Excerpt: https://docs.slint.dev/latest/docs/slint/guide/platforms/desktop/linux/general/

### GTK 4
- Linux accessibility uses AT-SPI. GTK 4 dropped ATK. Standard widgets are accessible by default. Roles are listed. VERIFIED: https://docs.gtk.org/gtk4/section-accessibility.html

## 2. Standards: which claim goes with which certificate

| Standard | Who claims it | Status |
|---|---|---|
| ISO 26262 ASIL D | Qt Safe Renderer 2.2 | Certificate, VERIFIED |
| ISO 26262 ASIL B (tool) | Altia Safety Monitor | Tool qualification, VERIFIED |
| IEC 61508 SIL 3 | Qt Safe Renderer 2.2 | Certificate, VERIFIED |
| IEC 62304 | Qt Safe Renderer: tool use only | VERIFIED; no product claim |
| IEC 62304 Ed. 2 | none | Committee draft 62A/1761/CD, comment period to 2026-11-27. Publication NOT FOUND. VERIFIED: https://iec.ch/ords/f?p=103:30:704763979858724::::FSP_ORG_ID,FSP_LANG_ID:1359,25 |
| DO-178C | LVGL Safe (target only) | RTCA: published 2011, excerpt https://rtca.org/do-178 |
| ARINC 661 | no product found | SAE: Part 1 and Part 2 current, dated 2024-02-08 (excerpt) |
| MISRA C:2023 and C:2025 | none found | C:2023 published April 2023; C:2025 published March 2025 and is the current edition. VERIFIED: https://misra.org.uk/misra-c |

A certificate covers one product and one scope. A library claim "compatible with" a standard is not a certificate.

## 3. Accessibility
- Windows: UI Automation providers expose UI elements to client software. VERIFIED (excerpt): https://learn.microsoft.com/en-us/windows/win32/winauto/uiauto-uiautomationoverview
- Linux: AT-SPI2 uses D-Bus on a separate accessibility bus. VERIFIED (excerpt): https://github.com/GNOME/at-spi2-core/blob/main/bus/README.md
- AccessKit: a cross-platform abstraction over accessibility APIs for toolkits that draw their own widgets. VERIFIED: https://accesskit.dev/
- accesskit-c: C bindings, CMake package, build needs Rust 1.87 or later and CMake 3.20 or later. Newest release read: v0.24.0 (06 Dec; year not shown in the excerpt). VERIFIED: https://github.com/AccessKit/accesskit-c

## 4. Internationalisation
- HarfBuzz: shaping engine. Newest release read: 15.2.0 (faster GSUB and GPOS, fixes for malformed fonts). Release date NOT FOUND. VERIFIED: https://github.com/harfbuzz/harfbuzz/releases. Users: Pango, which GTK uses, provides complex-text support through HarfBuzz (VERIFIED: https://gtk.org/docs/architecture/pango); Qt GUI can use HarfBuzz (VERIFIED: https://doc.qt.io/QT-6/qtgui-attribution-harfbuzz-ng.html).
- SheenBidi: C, Apache-2.0, Unicode Bidirectional Algorithm (UAX #9). Release notes mention Unicode 17.0.0. VERIFIED: https://github.com/Tehreer/SheenBidi
- FriBidi: 1.0.17 updates Unicode data to v18.0.0. 1.0.18 fixes out-of-bounds writes found by an automated scan. VERIFIED: https://github.com/fribidi/fribidi/releases. Licence: LGPL-2.1 or later. VERIFIED: https://github.com/fribidi/fribidi
- SDL3: SDL_StartTextInput enables text and IME events; it may show the screen keyboard and may block some key events. Since SDL 3.2.0. SDL_SetTextInputArea sets where the IME window appears. VERIFIED: https://wiki.libsdl.org/SDL3/SDL_StartTextInput and https://wiki.libsdl.org/SDL3/SDL_SetTextInputArea

## 5. Versioning, LTS and ABI
- SemVer 2.0.0: a version must declare its public API. MAJOR changes break the API. VERIFIED: https://semver.org/
- Qt: LTS 5 years from 6.8 (see section 1).
- GTK: the 2016 GTK+ post says an API stays until the next major version (VERIFIED: https://blog.gtk.org/2016/09/01/versioning-and-long-term-stability-promise). The current GTK 4 promise: NOT FOUND.
- Slint: no product LTS (section 1). Slint uses editions: a language change applies only when the project's edition is that release or newer. Excerpt: https://docs.slint.dev/latest/docs/slint/guide/language/concepts/editions.md

## 6. SBOM, Cyber Resilience Act (CRA), fuzzing, supply chain
- CRA dates. Entry into force 10 Dec 2024. Reporting obligations from 11 Sep 2026: early warning within 24 h, notification within 72 h, final report within 14 days after a fix (actively exploited) or one month (severe incident). Full application 11 Dec 2027. VERIFIED: https://digital-strategy.ec.europa.eu/en/policies/cra-reporting and https://www.cyberresilienceact.eu/regulation.html (copy of Regulation (EU) 2024/2847)
- CRA open source: only open-source software made available on the market in a commercial activity is in scope. Open-source stewards have obligations (Art. 24), including a cybersecurity policy and reporting from 11 Dec 2027. VERIFIED: https://digital-strategy.ec.europa.eu/en/policies/cra-open-source
- SBOM: CycloneDX 1.6 is ECMA-424 (1st edition, June 2024). SPDX 3.0.1 specification. VERIFIED: https://ecma-international.org/wp-content/uploads/ECMA-424_1st_edition_june_2024.pdf and https://spdx.github.io/spdx-spec/v3.0.1/. German BSI TR-03183-2 v2.1.0 (2025-08-20) requires CycloneDX 1.6 and SPDX 3.0.1 (excerpt): https://bsi.bund.de/SharedDocs/Downloads/EN/BSI/Publications/TechGuidelines/TR03183/BSI-TR-03183-2_v2_1_0.pdf
- OSS-Fuzz: a project must have a significant user base or be critical to global IT infrastructure. It needs fuzz targets, a seed corpus, a dictionary, and runs with ASan, UBSan and MSan. VERIFIED: https://google.github.io/oss-fuzz/getting-started/accepting-new-projects and https://google.github.io/oss-fuzz/advanced-topics/ideal-integration/
- SLSA v1.0: Build L1 provenance; L2 signed provenance from a hosted build; L3 hardened build platform. VERIFIED: https://slsa.dev/spec/v1.0/levels
- GitHub artifact attestations give SLSA v1.0 Build L2. VERIFIED: https://docs.github.com/en/actions/concepts/security/artifact-attestations
- Security policy: OpenSSF Scorecard checks for a published security policy (excerpt): https://github.com/ossf/scorecard/blob/main/docs/checks.md

## Techniques that Empennage can use

| Technique | Who uses it | Evidence URL | Expected effect | Cost or risk |
|---|---|---|---|---|
| Accessibility tree bridge via accesskit-c | AccessKit consumers | https://github.com/AccessKit/accesskit-c | One tree for UIA, AT-SPI and others | Rust 1.87+ build step; tree must stay in sync |
| Native UIA and AT-SPI adapters | GTK 4 (AT-SPI on Linux) | https://docs.gtk.org/gtk4/section-accessibility.html | Native behaviour | Two platform adapters to maintain |
| IME via SDL_StartTextInput and SDL_SetTextInputArea | SDL3 apps | https://wiki.libsdl.org/SDL3/SDL_SetTextInputArea | Composition and candidate window | Can show screen keyboard; can hide key events |
| HarfBuzz shaping and SheenBidi for bidi | Pango (GTK), Qt GUI (HarfBuzz) | https://gtk.org/docs/architecture/pango | Complex scripts, RTL text | Extra dependencies and Unicode data updates |
| Separate small certified renderer | Qt Safe Renderer | https://doc.qt.io/QtSafeRenderer/qtsr-delivery.html | Reuse of a certificate for the core | Commercial, and the product still needs its own safety case |
| MISRA C:2025 checks in CI | MISRA C users | https://misra.org.uk/misra-c | Fewer undefined-behaviour defects | Tool licence; deviations need records |
| OSS-Fuzz acceptance | OSS projects | https://google.github.io/oss-fuzz/getting-started/accepting-new-projects | Continuous fuzzing | Needs user base; fuzz targets to maintain |
| SLSA Build L2 via artifact attestations | GitHub Actions users | https://docs.github.com/en/actions/concepts/security/artifact-attestations | Verifiable build origin | Tied to GitHub |
| CycloneDX 1.6 and SPDX 3.0.1 SBOM | BSI TR-03183-2 | https://bsi.bund.de/SharedDocs/Downloads/EN/BSI/Publications/TechGuidelines/TR03183/BSI-TR-03183-2_v2_1_0.pdf | Supply chain transparency | SBOM generation in CI |
| Declared public API and SemVer | LVGL 9.6 (public and private headers) | https://semver.org/ | Predictable upgrades | Discipline per release |
| Five-year LTS branch | Qt | https://www.qt.io/development/qt-framework/qt-lts | Long support window | Backport load |

## Not found
- Certificates for Crank Storyboard, Embedded Wizard, TouchGFX, Altia (product-level), and Slint.
- LTS policies for TouchGFX, Altia, Crank and Embedded Wizard.
- Current GTK stability promise.
- IEC 62304 Edition 2 publication date (only the committee draft is found).
- LVGL accessibility API: NOT FOUND. The LVGL changelog and features page show no accessibility API. Sources: https://lvgl.io/docs/open/changelog/CHANGELOG and https://lvgl.io/features
- Measurement method for the Qt and LVGL RAM comparison.
