# EMBER Engine — Internal Project Status

This is an internal handoff note. User-facing documentation is listed in [the Documentation Center catalog](../knowledge-hub/catalog.json).

## Current repository state

- Repository: [jonjud/ember](https://github.com/jonjud/ember)
- Active branch: [develop](https://github.com/jonjud/ember/tree/develop)
- Project direction: C++20 is primary for Engine, Editor and native game code; Lua 5.5.1 is an optional embedded gameplay backend. EMBER remains 2D-first.
- Latest merged work: Task 5 EditorApplication decomposition, PR #78 — [Extract Editor startup scene workflow](https://github.com/jonjud/ember/pull/78), squash merge `6ebc6fa5ff72943004604abbb40faf5400cf1eb5`. PR #78 passed Windows Debug, Windows Release and Linux Clang ASan + UBSan.

## Completed roadmap work

- Task 4 — rendering sort order, sprite flipping, sprite/physics origin alignment and Renderer2D Logger integration. Design: [TASK4_RENDERING_ORIGIN_DESIGN.md](TASK4_RENDERING_ORIGIN_DESIGN.md).
- Task 6 — scene runtime optimization and dynamic-body render interpolation.
- Task 7 — component callback exception handling.
- Task 8 — SceneSerializer hardening.
- Task 9 — Lua runtime APIs, source cache and diagnostics. Design: [LUA_RUNTIME_TASK9_DESIGN.md](LUA_RUNTIME_TASK9_DESIGN.md).
- Task 10 — build and CI hardening.
- Task 12 — documentation cleanup and catalog packaging.
- Task 13 — Editor theme palette foundations.
- Task 5 — EditorApplication decomposition remains in progress. Shared EditorContext and focused panels cover status bar, Console, export, new project, Documentation Center, script source editor, Scene Hierarchy, Input Settings, Project Settings, Asset Browser, DockSpace, Inspector, Studio Branding, unsaved-scene dialog, unsaved-script exit dialog, Viewport, Code Relationship Graph and Menu Bar. PR #76 moved the remaining DockSpace, Menu Bar, Studio Branding modal and Inspector composition methods into `EditorApplicationPanels.cpp`. Focused services/controllers also cover script source file operations and validation, asset preview texture creation, startup scene loading, dialog-result queuing/processing, SDL event processing, platform lifecycle, component registration, startup user configuration, content discovery, font configuration, project settings adaptation and workflows, scene history, input bindings and Play Mode movement. The decomposition has additionally replaced several fixed-size Editor text/path buffers with `std::string` and moved large EditorApplication/script-buffer ownership off the stack. See merged PRs #13–#72 for implementation history.

## Now

- Task 5 — continue the measured EditorApplication decomposition. `EditorApplication.cpp` was 46,552 bytes after PR #78. This change moves project-session and asset-refresh member implementations into focused translation units, reducing the main file to approximately 39.8 KB; target remains below 40 KB with no oversized panel file. PR #77 extracted keyboard shortcut dispatch into `EditorKeyboardShortcutProcessor` while leaving ImGui capture, input rebinding, command ownership and Editor state in `EditorApplication`. PR #78 extracts startup-scene path resolution and loading orchestration into `EditorStartupSceneWorkflow`; EditorApplication retains scene-state application and user feedback. The current follow-up separates project-session and asset-refresh implementations from the main translation unit without changing ownership or behavior. Project/session initialization and remaining EditorApplication-owned responsibilities still need review. PR #71 extracted Script document open/reload/validate/save orchestration into `EditorScriptSourceWorkflow` and has been merged. PR #72 extracted Scene entity operations into `EditorEntityOperationsController` and is merged. PR #73 extracts safe Scene path resolution and serialization into `EditorSceneFileService`; EditorApplication retains scene dirty-state, selection, history and user feedback. PR #48 replaced Gizmo Mode and Pending Scene Change integer state with typed `enum class` values. PRs #50–#65 continued with typed UI state, heap-owned buffers, scene history, input bindings and Play Mode movement extraction.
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

Task 5 progress: PR #79 merged (project and asset lifecycle extraction). The Inspector multi-selection workflow is being split into its own translation unit next.
