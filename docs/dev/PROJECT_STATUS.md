# EMBER Engine — Internal Project Status

This is an internal handoff note. User-facing documentation is listed in the Documentation Center catalog.

## Current repository state

- Repository: https://github.com/jonjud/ember
- Main integration branch: develop
- Project direction: C++20 is primary for Engine, Editor and native game code; Lua 5.5.1 is an optional embedded gameplay backend. EMBER remains 2D-first.
- Latest merged work: Task 3 Slice 4, PR #86 — experimental Top-down Arena sample, Lua gameplay examples, API reference and walkthrough; squash merge d30362d1d9fcbc1fa431682d227c57bb8179dd68.
- Current work: Task 3 Slice 5 — verify the Top-down Arena project survives Windows export with its Lua sources, metadata, Scene and runtime dependencies; add automated packaging coverage and a manual standalone-runtime checklist.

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

## Current task — Task 3

Approved API design: TASK3_LUA_GAMEPLAY_API_DESIGN.md.

- Slice 1 (PR #83): per-Scene time context, ID-backed Entity facades, Scene lookup and hierarchy read access. Merged.
- Slice 2 (PR #84): Transform parity and safe physics queries. Merged; Windows Debug, Windows Release and Linux Clang ASan + UBSan passed.
- Slice 3 (PR #85): current-Entity AudioSource play/stop/status and validated UIButton click delivery to the owning script. Merged; Windows Debug, Windows Release and Linux Clang ASan + UBSan passed.
- Slice 4 (PR #86): experimental Top-down Arena project, six-Entity startup Scene, three Lua examples with asset metadata, Lua Gameplay API reference, guided walkthrough and Python structural validator. Merged. The sample remains experimental until manual Editor Play Mode acceptance.
- Slice 5 (current): automated export-package test and manual Windows standalone-runtime acceptance checklist. The test uses a fixture runtime and verifies package contents; it does not claim to launch the GUI runtime.

Do not expose Lua VM types, raw Entity pointers, Box2D handles or structural Entity/Component mutation through this API. Keep the public ScriptRuntime boundary language-neutral and preserve script fault isolation.

## Next delivery after Task 3 — First Editor Tester Build

The maintainer explicitly requested a downloadable Windows Editor build after Task 3 is complete. This is a required delivery item, not an optional future idea:

- [ ] Build the EMBER Editor as a Windows .exe.
- [ ] Stage all required DLLs, runtime libraries, assets and bundled documentation.
- [ ] Package the Editor and dependencies into a downloadable ZIP.
- [ ] Verify it launches on a clean Windows machine without development tools installed.
- [ ] Provide the build to the maintainer with a short tester checklist and a way to report issues.

This is separate from the existing game-export feature, which packages a user's game project into a standalone runtime.

## Manual verification still required

- [ ] Top-down Arena Editor Play Mode and script setup (see TOPDOWN_ARENA.md).
- [ ] Top-down Arena Windows export and standalone runtime launch (see TASK3_TOPDOWN_ARENA_EXPORT_VERIFICATION.md).
- [ ] Creating and opening both project templates.
- [ ] Play Mode movement and interaction.
- [ ] Exporting a project and launching the export outside the Editor.
- [ ] Editor visual behavior across DPI settings.
- [ ] Physical audio-device behavior where applicable.
- [ ] First Editor Tester Build clean-machine launch verification (after Task 3).

Do not mark these complete until the maintainer confirms them.

## Known gaps

- The Code Relationship Graph is an Editor-side prototype. clangd is optional; semantic coverage, overload/declaration identity and complete project-wide relationships are not guaranteed.
- Native C++ game-code build workflow is not yet complete.
- Profiler and EMBER Art Studio are not yet implemented.
- CI currently covers Windows Debug, Windows Release and Linux Clang ASan + UBSan. Do not advertise untested platforms.

## Verification policy

CI success confirms only the tested build and automated tests. It does not establish interactive Editor behavior, export-on-another-machine, DPI behavior, physical audio-device behavior, or clean-machine packaging. Record those separately and link the relevant checklist.
