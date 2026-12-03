# EMBER Engine — Internal Project Status

This is an internal handoff note. User-facing documentation is listed in the Documentation Center catalog.

## Current repository state

- Repository: https://github.com/jonjud/ember
- Main integration branch: develop
- Project direction: C++20 is primary for Engine, Editor and native game code; Lua 5.5.1 is an optional embedded gameplay backend. EMBER remains 2D-first.
- Latest merged work: Task 3 Slice 5, PR #87 — automated Top-down Arena Windows export-package integration test and manual standalone-runtime acceptance checklist; squash merge 8ca8dcd94c7916fdd73f26714cabf9b781ccd179.
- Current work: First Windows Editor Tester Build — package the Editor executable, SDL runtime DLLs, bundled fonts, offline documentation and legal notices into a downloadable ZIP; validate package contents in CI.

## Completed roadmap work

- Task 4 — rendering sort order, sprite flipping, sprite/physics origin alignment and Renderer2D Logger integration.
- Task 5 — EditorApplication decomposition size goal achieved. EditorApplication.cpp is 39,850 bytes; all 17 *Panel.cpp files are below 40 KB, with EditorViewportPanel.cpp largest at 38,212 bytes. This is source decomposition/maintainability work, not a reduction in compiled Editor binary size.
- Task 6 — scene runtime optimization and dynamic-body render interpolation.
- Task 7 — component callback exception handling.
- Task 8 — SceneSerializer hardening.
- Task 9 — Lua runtime APIs, source cache and diagnostics.
- Task 10 — build and CI hardening.
- Task 12 — documentation cleanup and catalog packaging.
- Task 13 — Editor theme palette foundations.

## Task 3 — Lua gameplay API and sample

Approved API design: TASK3_LUA_GAMEPLAY_API_DESIGN.md.

- Slice 1 (PR #83): per-Scene time context, ID-backed Entity facades, Scene lookup and hierarchy read access. Merged.
- Slice 2 (PR #84): Transform parity and safe physics queries. Merged; Windows Debug, Windows Release and Linux Clang ASan + UBSan passed.
- Slice 3 (PR #85): current-Entity AudioSource play/stop/status and validated UIButton click delivery to the owning script. Merged; Windows Debug, Windows Release and Linux Clang ASan + UBSan passed.
- Slice 4 (PR #86): experimental Top-down Arena project, six-Entity startup Scene, three Lua examples with asset metadata, Lua Gameplay API reference, guided walkthrough and Python structural validator. Merged. The sample remains experimental until manual Editor Play Mode acceptance.
- Slice 5 (PR #87): automated export-package test and manual Windows standalone-runtime acceptance checklist. Merged. The automated test uses a fixture runtime and verifies package contents; it does not launch the GUI runtime.

Do not expose Lua VM types, raw Entity pointers, Box2D handles or structural Entity/Component mutation through this API. Keep the public ScriptRuntime boundary language-neutral and preserve script fault isolation.

## Current delivery — First Editor Tester Build

The maintainer requested a downloadable Windows Editor build after Task 3. This is a required delivery item, separate from game export.

- [ ] Build the EMBER Editor as a Windows .exe.
- [ ] Stage SDL3 and SDL3_image DLLs beside the executable.
- [ ] Stage the Thai font, font license, offline documentation, project license and third-party notices.
- [ ] Validate every required package file and every documentation catalog page in CI.
- [ ] Upload a downloadable ZIP artifact from the Windows Release workflow.
- [ ] Verify first launch on a clean Windows machine without development tools installed.
- [ ] Provide the build with a tester checklist and issue-reporting instructions.

See FIRST_EDITOR_TESTER_BUILD.md. CI package validation is not a substitute for clean-machine launch testing.

## Manual verification still required

- [ ] Top-down Arena Editor Play Mode and script setup (see TOPDOWN_ARENA.md).
- [ ] Top-down Arena Windows export and standalone runtime launch (see TASK3_TOPDOWN_ARENA_EXPORT_VERIFICATION.md).
- [ ] Creating and opening both project templates.
- [ ] Play Mode movement and interaction.
- [ ] Exporting a project and launching the export outside the Editor.
- [ ] Editor visual behavior across DPI settings.
- [ ] Physical audio-device behavior where applicable.
- [ ] First Editor Tester Build clean-machine launch verification.

Do not mark these complete until the maintainer confirms them.

## Known gaps

- The Code Relationship Graph is an Editor-side prototype. clangd is optional; semantic coverage, overload/declaration identity and complete project-wide relationships are not guaranteed.
- Native C++ game-code build workflow is not yet complete.
- Profiler and EMBER Art Studio are not yet implemented.
- CI currently covers Windows Debug, Windows Release and Linux Clang ASan + UBSan. Do not advertise untested platforms.

## Verification policy

CI success confirms only the tested build and automated tests. It does not establish interactive Editor behavior, export-on-another-machine, DPI behavior, physical audio-device behavior, or clean-machine packaging. Record those separately and link the relevant checklist.
