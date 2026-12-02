# EMBER Engine — Internal Project Status

This is an internal handoff note. User-facing documentation is listed in [the Documentation Center catalog](../knowledge-hub/catalog.json).

## Current repository state

- Repository: [jonjud/ember](https://github.com/jonjud/ember)
- Active branch: [develop](https://github.com/jonjud/ember/tree/develop)
- Project direction: C++20 is primary for Engine, Editor and native game code; Lua 5.5.1 is an optional embedded gameplay backend. EMBER remains 2D-first.
- Latest merged work: Task 5 EditorApplication decomposition, PR #69 — [Extract Editor project settings workflows](https://github.com/jonjud/ember/pull/69), squash merge `a89ba88a453ef47a26ff8c1a711bcb6282de046a`.
- PR #69 CI passed Windows Debug, Windows Release and Linux Clang ASan + UBSan. PR #68 also extracted Script Validation Workflow and passed all required CI checks.

## Completed roadmap work

- Task 4 — rendering sort order, sprite flipping, sprite/physics origin alignment and Renderer2D Logger integration. Design: [TASK4_RENDERING_ORIGIN_DESIGN.md](TASK4_RENDERING_ORIGIN_DESIGN.md).
- Task 6 — scene runtime optimization and dynamic-body render interpolation.
- Task 7 — component callback exception handling.
- Task 8 — SceneSerializer hardening.
- Task 9 — Lua runtime APIs, source cache and diagnostics. Design: [LUA_RUNTIME_TASK9_DESIGN.md](LUA_RUNTIME_TASK9_DESIGN.md).
- Task 10 — build and CI hardening.
- Task 12 — documentation cleanup and catalog packaging.
- Task 13 — Editor theme palette foundations.
- Task 5 — EditorApplication decomposition remains in progress. Shared EditorContext and focused panels cover status bar, Console, export, new project, Documentation Center, script source editor, Scene Hierarchy, Input Settings, Project Settings, Asset Browser, DockSpace, Inspector, Studio Branding, unsaved-scene dialog, unsaved-script exit dialog, Viewport, Code Relationship Graph and Menu Bar. Focused services/controllers also cover script source file operations, startup scene loading, dialog-result queuing/processing, SDL event processing, platform lifecycle, component registration, startup user configuration, content discovery, font configuration, project settings adaptation, scene history, input bindings and Play Mode movement. The decomposition has additionally replaced several fixed-size Editor text/path buffers with `std::string` and moved large EditorApplication/script-buffer ownership off the stack. See merged PRs #13–#65 for implementation history.

## Now

- Task 5 — continue the measured EditorApplication decomposition. Project/session initialization and remaining EditorApplication-owned responsibilities still need review. PR #48 replaced Gizmo Mode and Pending Scene Change integer state with typed `enum class` values. PRs #50–#65 continued with typed UI state, heap-owned buffers, scene history, input bindings and Play Mode movement extraction.
- Keep project/scene state ownership in EditorApplication unless a cohesive independent owner is justified. Avoid wrappers that only forward one-line calls.
- Group two or three tightly related responsibilities per PR when that keeps the change cohesive; preserve behavior and add focused tests for extracted services.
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
