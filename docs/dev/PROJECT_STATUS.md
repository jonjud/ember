# EMBER Engine — Internal Project Status

This is an internal handoff note. User-facing documentation is listed in [the Documentation Center catalog](../knowledge-hub/catalog.json).

## Current repository state

- Repository: [jonjud/ember](https://github.com/jonjud/ember)
- Active branch: [develop](https://github.com/jonjud/ember/tree/develop)
- Project direction: C++20 is primary for Engine, Editor and native game code; Lua 5.5.1 is an optional embedded gameplay backend. EMBER remains 2D-first.
- Latest merged work: Task 5 EditorApplication decomposition, PR #41 — [Extract Unsaved Script Exit Dialog](https://github.com/jonjud/ember/pull/41), squash merge `9445a82ceb0a0fd3cb4ccc94ec1125f3177a6f87`.
- PR #41 CI passed Windows Debug, Windows Release and Linux Clang ASan + UBSan.

## Completed roadmap work

- Task 4 — rendering sort order, sprite flipping, sprite/physics origin alignment and Renderer2D Logger integration. Design: [TASK4_RENDERING_ORIGIN_DESIGN.md](TASK4_RENDERING_ORIGIN_DESIGN.md).
- Task 6 — scene runtime optimization and dynamic-body render interpolation.
- Task 7 — component callback exception handling.
- Task 8 — SceneSerializer hardening.
- Task 9 — Lua runtime APIs, source cache and diagnostics. Design: [LUA_RUNTIME_TASK9_DESIGN.md](LUA_RUNTIME_TASK9_DESIGN.md).
- Task 10 — build and CI hardening.
- Task 12 — documentation cleanup and catalog packaging.
- Task 13 — Editor theme palette foundations.
- Task 5 — EditorApplication decomposition is in progress. Shared EditorContext and focused panels have been introduced for status bar, Console, export, new project, Documentation Center, script source editor, Scene Hierarchy, Input Settings, Project Settings, Asset Browser, DockSpace, Inspector, Studio Branding, unsaved-scene dialog, unsaved-script exit dialog, Viewport, Code Relationship Graph and Menu Bar. Additional focused startup/platform services now cover dialog-result queuing and processing, SDL event processing, platform lifecycle, component registration, startup user configuration, content discovery and font configuration. See merged PRs #13–#41 for implementation history.

## Now

- Task 5 — continue the mechanical EditorApplication refactor. Remaining work includes reviewing project/session initialization and remaining EditorApplication-owned responsibilities. SDL event processing, thread-safe dialog-result queuing/processing, platform lifecycle, component registration, startup user preferences, content discovery and font configuration have been extracted. Keep project/scene state ownership in EditorApplication unless a clear independent owner is justified.
- Keep each implementation slice in its own PR. Preserve behavior and keep state ownership in EditorApplication unless a clear independent owner is justified.
- Refresh this status document whenever a roadmap milestone is merged.

## Next

- Task 3 — expanded Lua gameplay API and sample project. Requires a separate API/C++ callback design note and maintainer approval before implementation.
- Continue to use the approved task order recorded in the maintainer's `EMBER_AI_TASKS.md`. Do not infer that an item is complete solely from this status note if the task checklist disagrees.

## Manual verification still required

- Creating and opening both project templates.
- Play Mode movement and interaction.
- Exporting a project and launching the export outside the Editor.
- Editor visual behavior across DPI settings.
- Physical audio-device behavior where applicable.

Do not mark these complete until the maintainer confirms them.

## Known gaps

- The Code Relationship Graph is an Editor-side prototype. clangd is optional; semantic coverage, overload/declaration identity and complete project-wide relationships are not guaranteed.
- Native C++ game-code build workflow is not yet complete.
- CI currently covers Windows Debug, Windows Release and Linux Clang ASan + UBSan. Do not advertise untested platforms.

## Verification policy

CI success confirms only the tested build and automated tests. It does not establish interactive Editor, export-on-another-machine, DPI, or physical audio-device verification. Record those separately and link the relevant checklist.
