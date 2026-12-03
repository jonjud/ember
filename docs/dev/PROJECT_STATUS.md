# EMBER Engine — Internal Project Status

This is an internal handoff note. User-facing documentation is listed in [the Documentation Center catalog](../knowledge-hub/catalog.json).

## Current repository state

- Repository: [jonjud/ember](https://github.com/jonjud/ember)
- Main integration branch: [develop](https://github.com/jonjud/ember/tree/develop)
- Project direction: C++20 is primary for Engine, Editor and native game code; Lua 5.5.1 is an optional embedded gameplay backend. EMBER remains 2D-first.
- Latest merged work: Task 3 Slice 3, PR #85 — AudioSource controls and validated UI Button callback bridge; squash merge `f0bfd3c69f77745fbd3e14b02c6c4aea89999789`.
- Current work: Task 3 Slice 4 — Top-down Arena sample project and step-by-step documentation on `feature/task3-topdown-arena-sample`.

## Completed roadmap work

- Task 4 — rendering sort order, sprite flipping, sprite/physics origin alignment and Renderer2D Logger integration.
- Task 5 — EditorApplication decomposition size goal achieved. `EditorApplication.cpp` is 39,850 bytes; all 17 `*Panel.cpp` files are below 40 KB, with `EditorViewportPanel.cpp` largest at 38,212 bytes. This is source decomposition/maintainability work, not a reduction in compiled Editor binary size.
- Task 6 — scene runtime optimization and dynamic-body render interpolation.
- Task 7 — component callback exception handling.
- Task 8 — SceneSerializer hardening.
- Task 9 — Lua runtime APIs, source cache and diagnostics.
- Task 10 — build and CI hardening.
- Task 12 — documentation cleanup and catalog packaging.
- Task 13 — Editor theme palette foundations.

## Current task — Task 3

Approved API design: [TASK3_LUA_GAMEPLAY_API_DESIGN.md](TASK3_LUA_GAMEPLAY_API_DESIGN.md).

- Slice 1 (PR #83): per-Scene time context, ID-backed Entity facades, Scene lookup and hierarchy read access. Merged.
- Slice 2 (PR #84): Transform parity and safe physics queries. Merged; Windows Debug, Windows Release and Linux Clang ASan + UBSan passed.
- Slice 3 (PR #85): current-Entity AudioSource play/stop/status and validated UIButton click delivery to the owning script. Merged; Windows Debug, Windows Release and Linux Clang ASan + UBSan passed.
- Slice 4 (current implementation): experimental Top-down Arena project, six-Entity startup Scene, three Lua examples with asset metadata, Lua Gameplay API reference, guided walkthrough and Python structural validator wired into CTest. The sample remains marked experimental until manual Editor Play Mode acceptance. The automated validator does not claim to parse Lua or launch the Editor.
- Slice 5: export/runtime verification for the sample project.

Do not expose Lua VM types, raw Entity pointers, Box2D handles or structural Entity/Component mutation through this API. Keep the public ScriptRuntime boundary language-neutral and preserve script fault isolation.

## Next delivery after Task 3 — First Editor Tester Build

The maintainer explicitly requested a downloadable Windows Editor build after Task 3 is complete. This is a required delivery item, not an optional future idea:

- [ ] Build the EMBER Editor as a Windows `.exe`.
- [ ] Stage all required DLLs, runtime libraries, assets and bundled documentation.
- [ ] Package the Editor and dependencies into a downloadable ZIP.
- [ ] Verify it launches on a clean Windows machine without development tools installed.
- [ ] Provide the build to the maintainer with a short tester checklist and a way to report issues.

This is separate from the existing game-export feature, which packages a user's game project into a standalone runtime.

## Manual verification still required

- Creating and opening both project templates.
- Play Mode movement and interaction.
- Exporting a project and launching the export outside the Editor.
- Editor visual behavior across DPI settings.
- Physical audio-device behavior where applicable.
- First Editor Tester Build clean-machine launch verification (after Task 3).

Do not mark these complete until the maintainer confirms them.

## Known gaps

- The Code Relationship Graph is an Editor-side prototype. clangd is optional; semantic coverage, overload/declaration identity and complete project-wide relationships are not guaranteed.
- Native C++ game-code build workflow is not yet complete.
- Profiler and EMBER Art Studio are not yet implemented.
- CI currently covers Windows Debug, Windows Release and Linux Clang ASan + UBSan. Do not advertise untested platforms.

## Verification policy

CI success confirms only the tested build and automated tests. It does not establish interactive Editor behavior, export-on-another-machine, DPI behavior, physical audio-device behavior, or clean-machine packaging. Record those separately and link the relevant checklist.
