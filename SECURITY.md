# Security

## Report a vulnerability

Use [a private report on GitHub](https://github.com/Gopalzz-work/empennage/security/advisories/new). Do not open a public issue.

Give the version or the commit, the system, and the steps or the file that cause the problem. We answer as soon as we can. This is a small project, thus we cannot promise a time. We publish an advisory together with the correction, and we name you if you want this.

## Supported versions

| Version | Security corrections |
| --- | --- |
| `main` | yes |

No release exists yet. After version 1.0, the last minor version gets corrections.

## What Empennage protects

| Input | Protection |
| --- | --- |
| Theme files, font files, the clipboard and text from the user | The readers must accept each sequence of bytes. Fuzz tests and the address sanitizer check them in CI. A crash or a wrong memory access is a vulnerability. |
| Arguments of the app, for example a wrong pointer or a callback that writes outside its memory | No protection. The app is trusted. |
| Images that LVGL reads, if the app turns on its decoders | LVGL reads them. Its decoders for PNG, JPEG, GIF, BMP, WebP and SVG are off in the configuration of Empennage. |

- Empennage opens no network connection.
- The versions of all dependencies are fixed in `cmake/EmpPins.cmake`. We update them after a security advisory of LVGL, SDL3, FreeType or mimalloc.
- Each release has an SBOM and a signed build provenance. [docs/versioning.md](docs/versioning.md#make-a-release) has the command that checks a file.
