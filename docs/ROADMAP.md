# EMBER Engine Roadmap

> Live status, latest commit/CI and handoff: [PROJECT_STATUS.md](dev/PROJECT_STATUS.md).  
> Physics design decisions: [PHYSICS_DESIGN.md](PHYSICS_DESIGN.md). Editor workspace details: [EDITOR_WORKSPACE.md](EDITOR_WORKSPACE.md).

EMBER is a 2D-first C++20 engine. Each milestone should produce a buildable, testable vertical slice.

## Phase 1 — Engine Foundation
- [x] Initialize CMake project and integrate SDL3
- [x] Application entry point, window, and event loop
- [x] High-resolution frame timing
- [x] Keyboard input adapter
- [x] Frame-rate-independent movement proof of concept
- [x] Windows CI build
- [x] Verify interactive runtime behavior on Windows (manual checklist passed)
- [x] Complete structured logging foundation: bounded thread-safe Engine Logger, Editor Log Window, console/file sinks, and Scene Physics/Audio/Scripting diagnostic forwarding with duplicate-suppression tests (Windows CI #303–#315 Success)
- [x] Complete Log Window usability and operations: severity/text filters, per-user log directory, 5 MiB file rotation with one backup, and separate Editor/game-runtime log files (Windows CI #317–#318 Success)

## Phase 2 — 2D Core and Project Assets
- [x] Renderer2D, primitive drawing, and sprite API
- [x] BMP, PNG, and JPEG texture loading
- [x] Texture handles and reference-counted texture cache
- [x] Transform2D and Camera2D
- [x] Scene and Entity model with stable IDs
- [x] RenderComponent2D
- [x] AssetDirectory, AssetManager, AssetRegistry and import metadata
- [x] Versioned project and scene serialization/migration
- [x] Scene dirty-state tracking and Save / Discard / Cancel prompts
- [x] Pin Box2D v3.2.0 as private physics backend
- [x] PhysicsWorld facade, body/collider API and automated tests
- [x] Scene-owned physics simulation and transform synchronization

## Phase 3 — Editor
- [x] Dear ImGui editor integration isolated from ember_engine
- [x] Main editor layout and menu
- [x] Scene Hierarchy and Inspector
- [x] Asset Browser and 2D viewport
- [x] Entity picking, drag, Move/Rotate/Scale gizmos
- [x] Transform snapping and Local / World orientation
- [x] Play / Stop using isolated Scene clone
- [x] Play Mode movement with WASD / arrow keys
- [x] Duplicate/delete entities and dirty-state prompts
- [x] Persistent Input Settings and rebinding
- [x] Component Inspector: display, add, remove, edit registered components
- [x] Typed Inspector widgets: bool, int, float, string, Vector2, Enumeration, EntityReference
- [x] Physics debug overlay (box/circle collider outlines; Windows CI #113)
- [x] Undo / Redo: bounded serialized Scene snapshot history (100 entries / 16 MiB), in-memory SceneSerializer snapshot APIs, Edit menu and Ctrl+Z/Ctrl+Y/Ctrl+Shift+Z; excludes Play Mode state (Windows CI #46156677787 Debug + Release Success)
- [x] Undo transaction batching: viewport transform drags and continuous Inspector controls commit one history entry per gesture; flush pending Inspector edits before Undo/Redo, Save, Play Mode, New/Load Scene, Open Project and Exit (Windows CI #390, #396–#397, #400 Debug + Release Success)
- [x] Saved-position tracking: Undo/Redo dirty state follows the exact last-saved history cursor, including branch replacement, history eviction and unrecorded oversized snapshots (Windows CI #398 Debug + Release Success)
- [x] Multi-selection foundation: Ctrl+Click toggle, Shift+Click range, Ctrl+A, multi-Entity Duplicate/Delete, selection pruning and Inspector selection count (Windows CI #46157659408 Debug + Release Success)
- [x] Parent/Child Scene Hierarchy: validated same-Scene parent links, cycle prevention, ordered children/root listing, drag-drop reparenting and Unparent action, keep-world reparent semantics, local/world Transform composition, Runtime/Editor/Physics world-transform integration, parent serialization compatibility and detach-on-parent-delete behavior (Windows CI #46160846388 Debug + Release Success)
- [x] Multi-edit Inspector: shared Entity names, mixed-value display and safe atomic edits for shared registered Component properties; multi-selection Component add/remove with Play Mode mutation guards; AudioSource2D and ScriptComponent asset-reference dropdowns; repeated Entity targets are deduplicated before add/remove with regression coverage (Windows CI #388 / run 46166314445 and #402 Debug + Release Success)
- [x] Component ownership boundary: `Entity::GetComponents()` exposes a read-only collection even on mutable Entities; capacity reservation is routed through a Scene-state-guarded API; compile-time regression coverage prevents mutable collection access (Windows CI #404 Debug + Release Success)
- [x] Interactive Editor/runtime verification (Windows manual checklist passed; CI #132)
- [x] Windows Editor smoke test: launch/layout, hierarchy, Inspector, viewport, Entity/Transform editing, duplicate/delete (user-confirmed 2026-11-27)
- [x] Windows Physics Inspector workflow: PhysicsBody2D add/edit/remove and ColliderSet2D editing (user-confirmed 2026-11-27)
- [x] Windows Physics Debug Overlay, scene persistence, and Play/Stop verification (user-confirmed 2026-11-27)
- [x] SDL file-dialog callbacks enqueue copied results under a mutex; the Editor main loop performs all project/theme file I/O and state changes
- [x] Studio Branding modal uses a one-shot OpenPopup request and calls BeginPopupModal every frame
- [x] Bundle Noto Sans Thai under OFL 1.1, load it in the Editor and scale font/layout metrics for display DPI changes
- [x] Pin Dear ImGui docking release; add DockSpace workspace, Reset Layout and bottom status bar
- [x] Move fixed viewport/diagnostic colors and ImGui padding/spacing/rounding metrics into EditorThemePalette; preserve legacy .embertheme import compatibility
- [x] Combine Log and Script Diagnostics into a dockable Console with tabs

## Phase 4 — Game Systems
- [x] General component lifecycle and cloning API
- [x] Stable component type registry and factories
- [x] Generic component serialization and schema migrations
- [x] PhysicsBody2D, BoxCollider2D and CircleCollider2D configuration components
- [x] Physics component registration, serialization and Inspector properties
- [x] Scene PhysicsWorld ownership and lifecycle integration
- [x] Fixed timestep and transform synchronization
- [x] Scene physics integration tests: lifecycle, simulation, collision, invalid component combinations and teardown
- [x] Numeric physics configuration validation and disabled/static/kinematic body-mode tests
- [x] Collision/contact begin/end event API (engine-owned EntityId results; Windows CI run 45939999840)
- [x] Closest raycast and AABB overlap query API (engine-owned results, query filters and Scene EntityId mapping; Windows CI #121)
- [x] Query-filter category/mask and sensor inclusion tests (Windows CI #126)
- [x] Multiple colliders per entity (model #135; serialization/migration #151; runtime/query #155; contact aggregation #164; Inspector #169; overlay #170; Windows interactive checklist user-confirmed passed)
- [x] Physics Joints (PhysicsWorld API, serializable Revolute/Distance components, Entity-reference Inspector controls, Scene lifecycle integration, automated tests passed Windows CI #191, and final Windows Editor verification user-confirmed passed)
- [x] Animation (SpriteAnimation2D frame playback, Scene lifecycle, serialization, Inspector controls, sprite-sheet viewport preview, Renderer2D source-region API and multi-row frame tests; Windows CI #199 Success; user-confirmed all checks passed)
- [x] Audio implementation and Windows Editor verification (miniaudio runtime, AudioSource2D serialization/Inspector and safe Audio-asset picker, Scene asset resolution/playback, Play Mode runtime controls, safe Scene move/Stop lifetime, Editor Asset Browser preview, edge-case tests; Windows CI #219 Success; final Editor checklist user-confirmed passed)
- [x] UI authoring: Canvas/Panel/Text/Button components, serialization, Inspector, reference-resolution layout and Editor viewport preview (Windows CI #223 Success)
- [x] UI runtime pointer routing: Canvas-aware hit testing, topmost-button selection, pointer capture, hover/press/click state, click event generation and Editor viewport input-capture gating (viewport-aware routing CI #227 Success)
- [x] Deliver UI Button click events to runtime Component callbacks with end-to-end automated coverage (Windows CI #225/#226 Success)
- [x] Guard Scene click dispatch: require an active Entity with an enabled, interactable, valid UIButton2D before invoking callbacks (Windows CI #229/#230 Success)
- [x] Complete Windows Editor UI verification session (checklist: [UI_RUNTIME_VERIFICATION.md](UI_RUNTIME_VERIFICATION.md); user-confirmed passed)
- [x] Runtime Input Action Mapping implementation: named actions, multiple physical-key bindings, edge states, Editor rebind/custom-action UI, project persistence, and Scene-to-Component input forwarding (Windows CI run 46081947029 Success)
- [x] Final Windows Editor verification for Input Action Mapping (combined checklist: [SCRIPTING_RUNTIME_VERIFICATION.md](SCRIPTING_RUNTIME_VERIFICATION.md); user-confirmed passed 2026-11-28)
- [x] Scripting foundation: language-neutral ScriptRuntime host contract and serializable ScriptComponent
- [x] Scene scripting lifecycle integration: runtime initialization, per-Entity ScriptComponent instance ownership, OnCreate/OnUpdate/OnDestroy, fault isolation and diagnostics (Windows CI run 46091385853 Success)
- [x] Script asset type/import pipeline and Editor assignment workflow (language-neutral Script type, Editor assignment, `.lua` language tagging; CI runs 46092542143 and 46097066791 Success)
- [x] Evaluate embedded scripting runtime candidates; select Lua 5.5.1 as the first optional backend while preserving the language-neutral host contract
- [x] Implement Lua 5.5.1 backend: per-instance VM state, lifecycle callbacks, safe asset resolution and diagnostics (Windows CI run 46097066791 Success)
- [x] Expose minimal Entity/Transform/Input API to Lua without leaking Lua types into Engine interfaces (CI run 46097066791 Success)
- [ ] Task 3 — expanded Lua gameplay API and sample project: API slices 1–4 merged; Slice 5 adds automated Top-down Arena export-package coverage and a manual standalone-runtime acceptance checklist. Close after Windows Editor Play Mode and exported-runtime checks are confirmed (see [Task 3 design](dev/TASK3_LUA_GAMEPLAY_API_DESIGN.md)).
- [x] Integrate Lua backend with Editor Play Mode and add lifecycle/error/isolation/sandbox tests (instruction and memory budgets, protected initialization, pcall/xpcall budget enforcement, text-only loading; CI run 46097066791 Success)
- [x] Add Script Diagnostics window with Entity-aware diagnostics and scrollable message list (CI run 46101206269 Success)
- [x] Add built-in Script Source Editor for text Script assets, with 64 KiB limit, explicit save/discard, dirty-state protection, external-file conflict detection, failure-safe reload, atomic save replacement, bounded external-file conflict reads and Play Mode write guard (Windows CI runs 46105718716 and 46110556033 Success)
- [x] Combined Windows Editor verification for Input Action Mapping and Lua scripting workflow, including diagnostics, validation, save/reload, dirty-state and exit protection (user-confirmed passed 2026-11-28; Windows CI #288 Success)

## Phase 5 — Packaging and Quality
- [x] Windows game export / runtime executable: standalone `ember_runtime` target, safe Windows export service, runtime DLL staging and manifest, Editor `File > Export Windows Game...` workflow (Windows CI #320–#329 Success)
- [ ] Top-down Arena export/runtime acceptance: automated export-package test plus manual Editor Play Mode, exported Lua/asset verification and standalone Windows launch checklist ([checklist](dev/TASK3_TOPDOWN_ARENA_EXPORT_VERIFICATION.md))
- [ ] First EMBER Editor Tester Build after Task 3: package the Windows Editor as a downloadable ZIP containing the Editor `.exe` and required DLLs/dependencies; verify launch on a clean Windows machine without development tools, then provide the build and a tester checklist.
- [x] Built-in Project Templates: Blank 2D and 2D Starter, atomic creation, default movement bindings and Editor New Project workflow (Windows CI #332–#336 Success)
- [x] Automated tests executed in CI
- [ ] Profiler
- [ ] Code Relationship Graph: implementation includes optional clangd/LSP diagnostics, call hierarchy, definition navigation, direct inheritance, configuration-aware include relationships, and bounded workspace-only include traversal with start/cancel/coverage UI. Real-clangd nested traversal integration is covered by PR #109; post-merge CI run [47524470246](https://github.com/jonjud/ember/actions/runs/47524470246) passed all three jobs. Only maintainer visual verification across Dark/Light themes and DPI scales remains before closing this milestone. Composition/ownership edges and cross-revision stable symbol identity are intentionally deferred because current evidence does not justify them. See [CODE_RELATIONSHIP_GRAPH.md](CODE_RELATIONSHIP_GRAPH.md) and [CODE_GRAPH_UI_VERIFICATION.md](CODE_GRAPH_UI_VERIFICATION.md).
- [ ] User documentation and samples: detailed, task-oriented guides for every user-facing workflow, API references, troubleshooting, and runnable examples/projects that are validated against the Engine version

## Phase 6 — Extensibility and Studio Customization (planned)
These are strategic goals after the core engine, scripting workflow and packaging are stable. They are intentionally not prerequisites for the current scripting milestone.

- [x] Theme System v1: centralized shared palette tokens and consistent Dark/Light styling across Editor panels, text, accents, borders, Inspector, Hierarchy and viewport (Windows CI #12, Debug + Release Success)
- [x] Theme persistence and exchange v1: persist built-in Dark/Light preference and import/export validated `.embertheme` files (schema v1, 38 palette colors, bounded file size and atomic save; Windows CI run 46228187551 Debug + Release Success)
- [x] Persist imported custom theme selection across Editor restarts: store a stable `custom-theme.embertheme` copy in the per-user Preferences directory, restore it on startup, and fall back to Dark with a warning when the stored theme is missing or invalid (Windows CI run 46229517980, Debug + Release Success)
- [x] Studio branding foundation and authoring v1: versioned executable-adjacent configuration, validated brand/theme/accent fields, Editor authoring dialog, validation and atomic JSON export (Windows CI tracked in PROJECT_STATUS.md; manual visual verification pending)
- [ ] Multi-language scripting backends: add optional languages behind the language-neutral ScriptRuntime API; C++20 remains the primary engine/native language
- [ ] Bundled scripting runtime distribution: supported language runtimes are packaged/managed by EMBER so end users do not install separate Extensions or runtimes
- [ ] Extension API / SDK: stable, versioned public interfaces for third-party modules, with compatibility and lifecycle rules
- [ ] Custom Engine Distribution: documented SDK/build workflow allowing studios to assemble branded EMBER-based engine distributions with selected modules and workflows

### Extensibility design constraints
- Preserve a small, stable C++ engine core and keep Editor-only systems out of runtime libraries.
- Keep scripting VM details private behind ScriptRuntime; language backends are optional and independently testable.
- Define API/ABI versioning, module compatibility, licensing, platform support and packaging before promising third-party binary extensions.
- Treat studio-specific engine distributions as a long-term capability, not a requirement for the first usable EMBER release.

## Phase 7 — Knowledge Hub and Developer Experience (active)

EMBER documentation is a product feature, not an afterthought. The goal is for users to learn, build, troubleshoot and understand the Engine without depending on external tutorials or undocumented community knowledge.

### EMBER Knowledge Hub
- [x] Define a versioned documentation catalog with stable page IDs, categories, locale, tags and Engine-version metadata; validate every referenced Markdown page and version against CMake project version.
- [x] Establish task-oriented guide and runnable-example authoring standards, plus a versioned example-project catalog.
- [x] Bundle the complete Markdown documentation tree beside the Editor for offline distribution; add catalog validation to CTest when Python 3 is available.
- [x] Add an integrated offline Documentation Center window with searchable page titles, summaries, categories and tags; render Markdown headings, lists, quotes and code blocks from the versioned catalog.
- [x] Expand Markdown rendering v1: tables, HTTP(S)-only links, local images confined to the documentation root, inline code and basic language-aware code token highlighting; add regression tests for URL/path safety and table parsing.
- [x] Organize catalog navigation into Getting Started, Tutorials, Feature Guides, API Reference / Technical Reference, Troubleshooting, Release Notes and Example Projects; keep verification checklists separate and show empty sections explicitly.
- [x] Replace text-only contextual help lookup with stable documentation page IDs; add property-level Help entry points in the registered Component Inspector and map component types to their reference pages. (Windows CI pending)
- [x] Make documentation version-aware: prefer `documentation/versions/<installed-version>/` catalogs, fall back to the bundled default catalog with an explicit version-mismatch warning, and display installed/documentation versions in the Editor. (Windows CI pending)
- [x] Add validated source/API cross-links to Architecture, Physics, Audio and Scripting documentation; show declaration/implementation symbols with exact source line links in the Editor, and add stable documentation topic IDs in the corresponding public headers.
- [x] Support offline access to documentation in build and installed Editor distributions; allow an optional `EMBER_DOCUMENTATION_PATH` local override for separately downloaded updated documentation, with validated fallback to the bundled copy and source tree (Windows Debug + Release CI passed in run [46251637643](https://github.com/jonjud/ember/actions/runs/46251637643)).
- [x] Refresh the Play Mode guide to match named Input Actions, WASD/arrow-key movement, Lua lifecycle/input APIs and current runtime limitations.
- [x] Add a beginner 2D project walkthrough covering Blank 2D / 2D Starter creation, Editor panels, first Play Mode run and troubleshooting.

### Code Intelligence — Context-Aware Developer Assistance

EMBER Code Intelligence follows the vision in [CODE_INTELLIGENCE_VISION.md](dev/CODE_INTELLIGENCE_VISION.md).

The goal is not an autonomous developer or a heavyweight static-analysis suite. The goal is an Editor that understands enough of the current code and project context to offer unusually relevant, timely help — the kind of assistance that makes a developer wonder, "How did it know I needed that?"

**Delivery progression:** Quiet Intelligence (A) first → Active Intelligence (B) later → Adaptive Intelligence (C) only after the earlier stages prove useful. Each stage is optional, low-noise and evidence-based.

#### Existing foundation
- [x] Load and validate Clang `compile_commands.json` as build metadata, without treating it as semantic relationships.
- [x] Optional clangd/LSP integration, diagnostics, call hierarchy, definition navigation and direct inheritance queries.
- [x] Provenance-aware call, definition, inheritance and include relationship models with explicit query coverage.
- [x] Graph Explorer with navigation, expansion, filtering and direct include view.
- [x] Bounded project include traversal controller, independent of ImGui and the clangd process, with cancellation, session binding, workspace containment and resource budgets (PR #106; post-merge `develop` CI run [47391849836](https://github.com/jonjud/ember/actions/runs/47391849836) passed all three jobs).

#### Stage A — Quiet Intelligence (first user-facing target)
- [ ] Use the active file, caret position, selected symbol and current project state to identify relevant context.
- [x] First active-document slice: capture the Script Source Editor caret and offer a dismissible, evidence-linked validation action for dirty Lua scripts; deterministic model tests cover clean, validated, unsupported and invalid-caret cases (PR #113).
- [x] Use complete, already-loaded include edges in the active compile context to offer one dismissible related-file suggestion with both endpoints, include range and compile-context evidence; open only through an explicit user action, with no new LSP requests or traversal (PR #115).
- [ ] Offer nearby symbols, related files and source navigation when they are directly relevant.
- [x] First C++ related-file slice: offer one dismissible, evidence-linked include-file navigation suggestion from complete, already-loaded Include Graph data in the matching compile context; no new LSP requests or traversal (PR #115).
- [ ] Surface focused code actions and diagnostics at the point of need.
- [ ] Provide concise explanations generated from compiler/language-service facts and deterministic templates.
- [ ] Keep suggestions quiet: no unsolicited popups, no constant notifications and no automatic project-wide scans.
- [ ] Make every suggestion dismissible and traceable to its evidence.

#### Stage B — Active Intelligence (opt-in progression)
- [ ] Offer proactive but bounded suggestions when a clear work pattern or code context supports them.
- [ ] Suggest likely next steps, related files or checks without taking control away from the developer.
- [ ] Add configurable frequency, scope and quiet-hours/disable controls.
- [ ] Measure usefulness through explicit accept/dismiss feedback, not hidden behavioral profiling.

#### Stage C — Adaptive Intelligence (later, optional)
- [ ] Allow users to opt in to local, transparent preference learning from accepted/dismissed suggestions.
- [ ] Adapt ranking and presentation to user preferences without changing code or project state automatically.
- [ ] Provide inspectable, resettable preference data and a fully useful non-adaptive mode.

#### Design constraints and non-goals
- No LLM, cloud AI service or network dependency for Code Intelligence.
- No autonomous code edits; any future transformation must be an explicit user action with a reviewable diff.
- Do not build a general-purpose static-analysis platform, whole-program data-flow engine or autonomous agent as a prerequisite.
- Prefer existing compiler/clangd facts, the current Editor context and small deterministic rules.
- Keep clangd optional; gracefully degrade when it is unavailable.
- Keep indexing incremental, bounded and cancellable. Do not scan the whole project merely because a project was opened.
- Keep Code Intelligence Editor-side and modular; it must not add dependencies to the Engine runtime.
- Label uncertain or incomplete information honestly. Never invent relationships from filenames or text.

### EMBER Art Studio (planned)

A built-in pixel-art and sprite-animation workspace inspired by the workflow of dedicated pixel-art editors. This is an original EMBER tool, not a copy of Aseprite's code, branding or proprietary assets.

- [ ] Define an Editor-integrated Art Studio document model and non-destructive save format.
- [ ] Pixel canvas foundation: configurable canvas size, zoom/pan, pixel grid, pencil, eraser, color picker, line, rectangle, ellipse and fill tools.
- [ ] Undo/Redo history with bounded memory and predictable stroke transactions.
- [ ] Layer management: create, rename, reorder, visibility, opacity and safe deletion.
- [ ] Palette workflow: indexed/custom palettes, color editing and reusable palette assets.
- [ ] Frame/timeline workflow: frame creation/duplication/reordering, playback FPS and animation preview.
- [ ] Onion skin and animation preview controls.
- [ ] Import/export PNG and sprite sheets with validated frame layout/metadata.
- [ ] Integrate exported sprite/animation assets with EMBER Asset Browser, import pipeline and SpriteAnimation2D workflow.
- [ ] Add task-oriented documentation and sample assets; test document parsing, editing operations, history and export in CI.

**Delivery order:** canvas + basic tools → history → layers/palettes → frames/timeline → onion skin → export → Engine integration. Keep Art Studio editor-only and keep its document model independent from runtime rendering APIs.

### Example Ecosystem and Documentation Quality
- [x] Define required example project contents, metadata and runnable-status validation rules.
- [ ] Provide runnable, progressively structured examples: minimal feature examples, complete gameplay patterns and small sample games (for example platformer, top-down RPG and shooter).
- [ ] Every example includes prerequisites, step-by-step instructions, complete source/assets, expected result, common mistakes and the supported Engine version.
- [ ] Add copyable code snippets and downloadable/openable example projects where appropriate.
- [ ] Validate examples in CI or dedicated sample-build jobs; examples advertised as runnable must actually build and run through automated checks where feasible.
- [ ] Treat documentation updates and example updates as part of each feature's Definition of Done; public APIs and Import/Export formats require reference pages and detailed workflow guides.

### Architecture and delivery constraints
- Keep the first Knowledge Hub release useful without requiring network access.
- Generate API metadata from source annotations/reflection where practical; do not maintain duplicated API facts by hand when they can be generated reliably.
- Separate documentation content, indexing, graph visualization and Editor presentation behind small interfaces so they can evolve independently.
- Deliver in small slices: documentation structure and version metadata first, integrated viewer/search next, contextual help and API links after that, then semantic code graph and broader sample library.
- Do not make code-graph visualization a prerequisite for the first Documentation Center release.

## Scripting language policy
- C++20 is EMBER's primary and first-class implementation language for the Engine, Editor and native game code.
- Keep the Engine's public scripting host API language-neutral; never expose VM-specific types or pointers across it.
- Additional gameplay scripting languages may be supported through optional embedded runtimes. Their required runtime must be bundled/managed by EMBER so game users do not install separate Extensions or language runtimes.
- Prefer a built-in Editor workflow for selecting and using supported languages; extensions are not the required distribution mechanism for language support.
- A C++ development toolchain is still required to compile native C++ game code. The no-extra-install goal applies to end-user runtime setup and optional embedded scripting languages, not to removing the compiler requirement for C++ development.
- Do not select or add a concrete embedded language/runtime until its integration cost, licensing, platform support, debugging, packaging and API needs have been reviewed.

## Development rules
1. Keep third-party dependencies behind narrow engine-facing interfaces.
2. Keep editor code separate from runtime code.
3. Prefer small, buildable milestones.
4. Distinguish CI compilation/tests from interactive runtime verification.
5. Update [PROJECT_STATUS.md](PROJECT_STATUS.md) whenever the active milestone, current HEAD or CI status changes.

## Next focused milestone
- Beginner documentation slice is complete: GETTING_STARTED_2D.md walks through creating a 2D Starter project and running its Player; PLAY_MODE.md documents the current Input Action and Lua integration. The catalog includes the new guide. The Code Relationship Graph now includes call hierarchy, optional clangd definition lookup/navigation and direct base/derived inheritance queries (PRs #95–#98). PR #98 added direct inheritance; PR #100 recorded the include/dependency investigation and its post-merge `develop` CI run [47229212545](https://github.com/jonjud/ember/actions/runs/47229212545) passed on Windows Debug, Windows Release and Linux Clang ASan + UBSan. Interactive visual verification of inheritance remains a maintainer check. The first Editor-only clangd `textDocument/documentLink` prototype is now implemented on a feature branch; real-clangd fixture and fake-server validation are pending CI. See [Include/Dependency Graph Design](dev/INCLUDE_DEPENDENCY_GRAPH_DESIGN.md). Do not infer relationships from filenames or text.
- Windows Runtime/Editor workflow hardening, Undo/Redo, multi-selection, Parent/Child hierarchy and Multi-edit Inspector are implemented and automated-tested. Multi-edit Inspector is complete through commit `440c729` and Windows CI run `46166314445` (Debug and Release Success): shared Entity names, mixed-value display, safe atomic shared-property edits, multi-Entity Component add/remove with Play Mode guards, and Audio/Script asset-reference selection.
- Scene lifecycle safety is now complete: Component ownership is read-only, structural mutation is rejected during lifecycle callbacks, `Stop()`/`Clear()` teardown is deferred safely when callbacks are active, recursive `Update()` and invalid `Start()` transitions are guarded, and regression coverage passes Windows CI #5 in Debug + Release. Combined manual Windows verification of Blank 2D/2D Starter creation, Play Mode movement, Windows export contents and launching exported runtime outside Editor remains pending; do not mark interactive verification complete until user confirmation. C++20 remains the primary Engine/Editor/native language; Lua is an optional gameplay scripting backend.
- Custom theme persistence is now complete through commit `b7553e1`; Windows CI run `46229517980` passed Debug + Release. The Editor stores an independent copy in the per-user Preferences directory and safely falls back to Dark if restoration fails.
- Studio branding foundation v1 is implemented through commit `32c7f93`: an optional versioned `ember-studio.json` beside the Editor executable sets studio name, default Dark/Light theme and accent color. Invalid configurations are ignored safely; saved user theme preferences override the studio default. The feature and tests are Editor-only.
- Editor workspace hardening is implemented through `7f3ba1a`: SDL dialog result queue, one-shot Studio Branding popup, bundled OFL Thai font with DPI-aware scaling, pinned ImGui docking workspace, Reset Layout, bottom status bar, expanded theme palette/metrics and Console tabs. Windows CI runs `46234817544` and `46235011269` passed Debug + Release, including the DPI-change follow-up. See [EDITOR_WORKSPACE.md](EDITOR_WORKSPACE.md). Manual visual verification of docking, Thai glyph rendering and DPI transitions remains pending. Phase 7 Knowledge Hub foundations are now in place: versioned documentation catalog, metadata validation, authoring templates, example catalog contract and offline Editor documentation bundle. Next: implement the integrated searchable Documentation Center; code relationship graph remains a separate compiler-aware milestone. Keep additional scripting backends, Extension API/SDK and studio-custom Engine distributions as later strategic goals.

- [x] Scene lifecycle safety: reject structural Entity/Component mutation during lifecycle callbacks; defer `Stop()` and `Clear()` safely during `OnCreate`, `OnUpdate` and `OnDestroy`; ignore recursive `Update()` and invalid `Start()` transitions; regression tests cover reentrant transitions and deferred teardown (Windows CI #5, Debug + Release Success).


### Code Relationship Graph — compiler-aware foundation
- [x] Add a validated loader for standard Clang `compile_commands.json` entries, preserving raw command or argument arrays and resolving relative paths.
- [x] Add isolated automated tests for valid entries, path resolution, optional output metadata and malformed input.
- [ ] Integrate Clang tooling/AST parsing; do not label compilation metadata as semantic relationships.
- [ ] Add stable symbol identities, source ranges and provenance-tagged semantic edges.
- [x] Add optional clangd `textDocument/definition` lookup and validate header declaration → source definition results; retain validated Location / LocationLink targets in the graph data model (PR #95; post-merge CI run 47089390492 passed).
- [x] Render definition links and source navigation in the Editor Graph Explorer; retain per-symbol lookup coverage and avoid claiming cross-revision stable identity from URI/range locations (PR #96; post-merge `develop` CI run 47104894301 passed on Windows Debug, Windows Release and Linux Clang ASan + UBSan).
- [x] PR #98 implements compiler-aware direct inheritance relationships through optional clangd type-hierarchy requests, with explicit provenance, per-symbol base/derived coverage and fake/real clangd tests; PR CI and post-merge `develop` CI run [47125498650](https://github.com/jonjud/ember/actions/runs/47125498650) passed. Maintainer visual verification remains pending.


## 2026-11-30 — Optional real-clangd integration test

- [x] Add a separate CTest integration target that discovers clangd through `EMBER_CLANGD_PATH` or `PATH`.
- [x] Exercise the real LSP initialize handshake, translation-unit open, call-hierarchy preparation and outgoing-call resolution using a temporary two-function C++ fixture.
- [x] Return CTest skip code 77 with an actionable message when clangd is unavailable; clangd remains optional and is not fetched, bundled or linked into EMBER.
- [ ] Validate the integration test on a machine/CI runner with clangd installed; fake-server protocol tests remain the deterministic baseline when clangd is absent.
- [x] Expand semantic graph coverage with declaration/definition navigation and direct inheritance (PRs #95–#98).
- [ ] Investigate compiler-backed include/dependency relationships and composition/ownership; validate available clangd/LSP or build-system data before designing graph edges.


### Code Relationship Graph — current completion boundary (2026-12-05)

- [x] Integrate bounded include traversal into Graph Explorer with explicit start/cancel, progress counts, result summary and partial/failure reporting (PR #108).
- [x] Validate nested project traversal using real clangd, including translation-unit and nested-header edges (PR #109; post-merge CI run [47524470246](https://github.com/jonjud/ember/actions/runs/47524470246), all three jobs passed).
- [x] Decide composition/ownership relationship scope: defer until an authoritative evidence source and concrete user-facing use case exist; do not infer ownership from member names or pointer/reference syntax.
- [x] Decide stable symbol identity scope: defer cross-revision identity; current URI/range/kind/name IDs are snapshot/session-scoped and sufficient for current navigation.
- [ ] Maintainer visual acceptance: inheritance and include traversal UI in Dark/Light themes at multiple DPI scales; follow [CODE_GRAPH_UI_VERIFICATION.md](dev/CODE_GRAPH_UI_VERIFICATION.md).

