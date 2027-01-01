# Contribute to Empennage

1. For a new feature, open an issue first. `docs/roadmap.md` has the plan, and `docs/adr/` has the decisions.
2. Read `docs/modules.md` before you change a header, and `GLOSSARY.md` for the names.
3. Write a test that fails without your change. `docs/testing.md` describes the tests.
4. Run these commands on Windows, or the same commands with `linux-gcc-debug` on Linux:

   ```sh
   cmake --preset windows-msvc
   cmake --build --preset windows-msvc-debug
   ctest --preset windows-msvc-debug
   cmake -P tools/code-rules/check.cmake
   ```

5. After a change of a public header or a build option, run `cmake -P tools/api-guide/update.cmake`.
6. Add one line to `CHANGELOG.md` if an app developer can see the change. A change for version 1.1 goes to the section "1.1.0 (not released)". The section "Unreleased" is version 1.0.
7. Open a pull request to `main`. All CI jobs must pass, except "Newest LVGL code".

A new dependency needs an ADR with its size and its license. A change that makes the first example larger than its limit needs a reason in the commit. A change of the public API must obey `docs/versioning.md`.

Your contribution gets the [MIT license](LICENSE) of the project. For a vulnerability, read [SECURITY.md](SECURITY.md).
