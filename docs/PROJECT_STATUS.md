# EMBER Engine — Living Project Status

> เอกสารนี้เป็น Single Source of Truth สำหรับสถานะงานและการส่งต่องานระหว่างบทสนทนา  
> ดูภาพรวมที่ [ROADMAP.md](ROADMAP.md), โครงสร้างที่ [ARCHITECTURE.md](ARCHITECTURE.md), และ Physics decisions ที่ [PHYSICS_DESIGN.md](PHYSICS_DESIGN.md)

## 1. สถานะปัจจุบัน

Latest implementation note: commit `c77db5f` passed Windows Debug + Release CI (run `46294619072`). It fixed a test fixture that stopped waiting before the configured five-second LSP timeout; timeout behavior itself is now covered.

| รายการ | ค่า |
|---|---|
| Repository | [jonjud/ember](https://github.com/jonjud/ember) |
| Active branch | `develop` |
| Stable branch | `main` |
| Last code commit | `c77db5f` — LSP request timeout and pending-request handling; Windows Debug + Release CI passed. Transport failure completion is the active hardening slice. |
| Latest verified code HEAD | `c77db5fc8ee8133422f4cb2fa0191200ec9f7848` on `develop`; Windows Debug + Release CI passed |
| Last verified code CI | [EMBER Windows CI](https://github.com/jonjud/ember/actions/runs/46294619072) — **Success**; Windows Debug and Release passed, including request timeout tests |
| Latest verified CI | Success — LSP timeout handling, Windows Debug + Release (run 46294619072) |
| Latest documentation CI | Editor workspace documentation is included in this docs refresh; see latest code CI above |
| Last completed milestone | LSP request timeout handling; Windows CI run 46294619072 passed Debug + Release. |
| Active milestone | Phase 7 Code Relationship Graph: harden pending-request completion on transport failures, then validate against real clangd. See CODE_RELATIONSHIP_GRAPH.md. |
| Physics backend | Box2D v3.2.0, pinned via FetchContent; wrapped by EMBER-owned PhysicsWorld API |

> CI Success ยืนยัน Windows build และ automated tests; interactive verification เป็นผลทดสอบแยกต่างหากจากผู้ใช้

## 2. สิ่งที่เสร็จแล้ว

### Structured Logging & Diagnostics — foundation complete (Windows CI passed)
- [x] Add bounded, thread-safe Engine Logger API with severity filtering, sequence/timestamp/thread metadata, snapshots, clear and concurrent-writer tests (Windows CI #303 Success)
- [x] Add Editor Log Window with severity/category/message display, severity colors, clear action and bounded-entry counter; log key Editor lifecycle, Play Mode, Scene save and Asset scan events (Windows CI #304 Success)
- [x] Add ConsoleLogSink and FileLogSink; sink callbacks execute outside Logger history lock and sink exceptions are isolated (Windows CI #306 and follow-up #314 Success)
- [x] Forward Scene Physics, Audio and Scripting diagnostics into Engine Logger with severity/category metadata and duplicate-forward suppression (Windows CI #315 Success)
- [x] Add isolated tests for history, recording sink, file sink, zero-capacity sink and concurrent writers (Windows CI #303–#315 Success)
- [x] Improve Log Window usability with severity/text filtering (Windows CI #317 Success)
- [x] Store Editor/runtime logs in the SDL per-user preference directory; rotate at 5 MiB and retain one `.1` backup (Windows CI #318 Success)
- [x] Separate Editor and game-runtime Logger/file outputs; Play Mode Scene diagnostics go to the runtime logger (Windows CI #318 Success)
- [x] Add automated file-rotation coverage (Windows CI #318 Success)


### Windows game export / runtime packaging — implementation complete (Windows CI passed; manual verification pending)
- [x] Add standalone `ember_runtime` target without Editor/ImGui dependencies; load project config, assets, startup Scene, runtime components, input, Renderer2D, audio and Lua scripts (Windows CI #320 Success)
- [x] Add safe Windows export service with project-root/output validation, asset and startup-scene copying, manifest generation and automated safety tests (Windows CI #321–#322 Success)
- [x] Stage and package runtime DLL dependencies beside the executable; record dependency names and startup Scene in `ember-export.json` (Windows CI #323–#327 Success)
- [x] Add Editor `File > Export Windows Game...` workflow with saved-scene/Play Mode guards and export diagnostics (Windows CI #328–#329 Success)
- [ ] Manual Windows verification: export a real project, inspect output folder, launch exported game on a machine/session without Editor, and verify assets/audio/Lua runtime behavior

### Project Templates — implementation complete (Windows CI #332–#336 passed; manual verification pending)
- [x] Add built-in Blank 2D and 2D Starter template descriptors and project creation service
- [x] Create project files, asset/scenes folders, valid configuration and serialized startup scene using a staging directory; refuse to overwrite existing destinations
- [x] Configure default MoveLeft/MoveRight/MoveUp/MoveDown actions with A/D/W/S and arrow-key bindings
- [x] Add a Starter Player entity with visible 2D render component and movement enabled
- [x] Add Editor `File > New Project...` workflow to select name, directory and template, then open the created project
- [x] Add automated tests for configuration, startup Scene loading, AssetRegistry scan, Player setup, bindings and overwrite protection (Windows CI #332–#336 Success)
- [ ] Manual verification: create/open both templates in Editor, inspect Player movement in Play Mode, then export and launch one template outside Editor

### Scripting authoring
- [x] Lua Script syntax preflight with actionable line/column diagnostics and validation-state reset on open/reload/discard (Windows CI run 46105064345 Success)
- [x] Lua 5.5.1 gameplay scripting backend; C++20 remains the primary Engine/Editor implementation language
- [x] Script Diagnostics window with Entity-aware fault messages (Windows CI #269 Success)
- [x] Initial Script Source Editor workflow (Windows CI #270 Success)

### Engine / Editor foundations
- [x] Built-in Script Source Editor for text Script assets: open from Asset Browser, edit/save, 64 KiB cap, explicit discard and unsaved-close protection (Windows CI run 46102606726 Success)
- [x] Detect external source changes before save and reload only when the Editor buffer is clean (Windows CI run 46104170651 Success)
- [x] Failure-safe reload and atomic save replacement; failed reads preserve the current buffer and failed replacement preserves the original file (Windows CI run 46105718716 Success)
- [x] Bound external Script Source conflict reads to 64 KiB and detect file growth during reads before comparing snapshots (Windows CI run 46110556033 Success)
- [x] Protect unsaved Script and Scene changes on application exit, including the window-close request (Windows CI run 46108460101 Success)
- [x] CMake/C++20, SDL3 application loop, timing and input foundation
- [x] Renderer2D, Transform2D, Camera2D, Scene/Entity
- [x] AssetDirectory, AssetManager, AssetRegistry, texture cache and import metadata
- [x] Versioned project/scene/asset serialization and migration
- [x] Editor hierarchy, Inspector, viewport, gizmos, Play/Stop with isolated Scene clone
- [x] Generic Component lifecycle, clone, registry, factory, serialization and schema migrations
- [x] Add/remove registered Components through Editor UI
- [x] Typed Inspector property descriptors and widgets: bool, int, float, string, Vector2, Enumeration, EntityReference

### Scene lifecycle safety — complete (Windows CI #5 passed)
- [x] Protect Component ownership: read-only `Entity::GetComponents()` collection and Scene-state-guarded capacity reservation
- [x] Reject structural Entity/Component mutation during `OnCreate`, `OnUpdate` and `OnDestroy` callbacks
- [x] Defer `Stop()` and `Clear()` until active lifecycle callbacks/entity iteration reach a safe boundary
- [x] Ignore recursive `Scene::Update()` and prevent invalid `Start()` transitions during teardown
- [x] Add regression coverage for callback-triggered Stop/Clear, recursive Update, and Start during OnDestroy
- [x] Windows CI #5: Debug and Release Configure/Build/Engine Tests passed

### UI System — complete (Windows Editor verified)
- [x] Add serializable UICanvas2D and UIPanel2D components with validation and Clone support
- [x] Register UI components and expose reference resolution, geometry, color and enabled properties in Inspector
- [x] Add reference-resolution layout with aspect-preserving scale and letterboxing
- [x] Add automated tests for serialization, cloning, validation and viewport layout (Windows CI #221 Success)
- [x] Render enabled UI panels as a screen-space overlay in the Editor viewport
- [x] Add serializable UI Text and Button components with validation, cloning and Inspector properties
- [x] Render UI Text and Button previews in the Editor viewport
- [x] Add runtime UI pointer routing, Canvas-aware hit testing, transient hover/press/click state and Editor viewport input-capture gating
- [x] Dispatch UI Button click events to runtime Component callbacks; end-to-end automated coverage verifies pointer release, outside-release cancellation, non-Button entities and disabled/non-interactable Buttons
- [x] Complete Windows Editor UI verification (user-confirmed passed)

### Physics — completed slices
- [x] Pin Box2D v3.2.0 and isolate it behind private engine implementation
- [x] Define units, coordinate conversion, ownership and lifecycle rules in [PHYSICS_DESIGN.md](PHYSICS_DESIGN.md)
- [x] Implement engine-owned PhysicsWorld RAII facade and body/collider API
- [x] Automated PhysicsWorld tests
- [x] Add serializable configuration components: PhysicsBody2D, BoxCollider2D, CircleCollider2D
- [x] Add ColliderSet2D with stable ColliderId generation, lookup/removal, validation and clone tests (CI #135)
- [x] Add canonical ColliderSet2D serialization and legacy Box/Circle Scene migration (CI #151)
- [x] Register physics component types, serializers/deserializers and Inspector properties
- [x] Add Vector2 Inspector controls and enum dropdown support
- [x] Scene owns PhysicsWorld during runtime and builds bodies/colliders from entity components
- [x] Fixed 1/60 s simulation step with bounded accumulator, frame-delta clamp and substep cap
- [x] Dynamic body -> Entity Transform2D synchronization; static/kinematic transform -> physics synchronization
- [x] Scene Stop tears down runtime physics; runtime handles remain transient and are not cloned/serialized
- [x] Scene physics tests: lifecycle, falling/collision, invalid collider configurations, NaN delta, stop/clone behavior
- [x] Link PhysicsWorld and Box2D into all Scene-based test targets
- [x] Validate physics body/collider numeric configuration and keep failed collider creation atomic
- [x] Test disabled bodies and static/kinematic transform authority
- [x] Add Editor viewport Physics debug overlay for box/circle collider outlines (CI #113)
- [x] Add engine-owned PhysicsWorld Begin/End contact events mapped to Scene EntityIds
- [x] Add closest raycast and AABB overlap queries with engine-owned query filters/results and Scene EntityId mapping
- [x] Create multiple ColliderSet2D Box/Circle shapes on one PhysicsBody; preserve per-shape query filters and Entity-level query deduplication (CI #155)
- [x] Aggregate overlapping shape-pair contact transitions into one Entity-pair Begin/End event (CI #164)
- [x] Add Inspector list editing for ColliderSet2D: Add Box/Circle, duplicate, remove, edit geometry/material/filter properties (CI #169)
- [x] Extend Physics Debug Overlay to draw every ColliderSet2D Box/Circle entry, retaining sensor/solid colors and legacy fallback (CI #170)
- [x] Verify query category/mask filtering, sensor inclusion and Scene forwarding
- [x] Verify Physics Debug Overlay and Play Mode interactively on Windows for the original single-collider slice (user-confirmed; CI #132)
- [x] Verify multi-collider Inspector, overlay, persistence/migration and Play Mode interactively on Windows (user-confirmed; checklist: [PHYSICS_RUNTIME_VERIFICATION.md](PHYSICS_RUNTIME_VERIFICATION.md))
- [x] Collect contact events after each fixed simulation step; Scene exposes the latest Update's events until next Update
- [x] Wake touching dynamic bodies when a transform-driven static/kinematic body moves so contact separation can be processed
- [x] Add engine-owned PhysicsJointHandle and Revolute/Distance joint descriptors with create/destroy/count API; keep Box2D joint handles private
- [x] Add joint validation and lifetime tests: invalid same-body/length/limits, explicit destruction, and automatic cleanup when a body is destroyed
- [x] Physics Joints: serializable Revolute/Distance components, Entity references, Scene lifecycle, Inspector picker, serialization and edge-case tests (Windows CI #191; final Windows Editor verification user-confirmed passed)
- [x] SpriteAnimation2D: frame playback, Scene component updates, serialization, Inspector controls, sprite-sheet viewport preview, source-region rendering API and multi-row frame tests (Windows CI #199 Success; user-confirmed all checks passed)
- [x] Add serializable RevoluteJoint2D and DistanceJoint2D authoring components with EntityId references and cloned configuration
- [x] Create Scene joints after all eligible bodies; validate self/missing/disabled/invalid references and convert pixel anchors/length to physics meters
- [x] Expose Connected Entity selection and joint settings in the Editor Inspector
- [x] Add component-registry, Scene lifecycle, and full Scene serialization round-trip tests for joint references

## 3. Physics decisions to preserve
- Box2D v3.2.0 is private; Box2D types must not leak into public Scene/Entity/Component/Editor APIs.
- A running Scene owns its PhysicsWorld; Editor Play Mode operates on an isolated Scene clone.
- Physics units are meters; conversion is 100 pixels = 1 meter.
- EMBER world uses positive Y downward; default gravity points positive Y.
- Entity Transform2D position maps to body origin; rotation is radians.
- Collider geometry is explicit, never inferred from sprite/render size.
- Physics handles are runtime-only and never serialized or cloned as raw backend IDs.
- Fixed timestep is 1/60 s with bounded accumulator and substeps.
- ColliderSet2D is the canonical multi-shape configuration: one PhysicsBody2D owns an ordered set of Box/Circle shapes. Legacy BoxCollider2D/CircleCollider2D inputs migrate to one-entry sets during Scene loading; conflicting combinations are rejected.
- Collider without PhysicsBody2D is skipped with a diagnostic.
- Dynamic bodies are physics-authoritative; static and kinematic bodies are transform-authoritative.

## 4. Current limitations / next milestone

### Runtime Input Action Mapping — complete and Windows Editor-verified
- [x] Named action bindings with multiple SDL physical scancodes, duplicate/unknown-key rejection, bind/unbind/clear/rename and default movement map
- [x] Per-frame action state with Down / Pressed / Released edges
- [x] Editor Input Settings: rebind, add secondary key, create/rename/delete custom actions, conflict prevention and reset-to-default
- [x] Persist input bindings in the project configuration with schema-v1 compatibility and validation
- [x] Feed the current InputActionState into running Scene Components; Editor Play Mode uses named movement actions
- [x] Automated coverage: InputMap transitions, project configuration persistence, and Scene-to-Component input forwarding
- [x] Windows CI run [46081947029](https://github.com/jonjud/ember/actions/runs/46081947029) — Success
- [x] Final interactive Windows Editor verification: combined checklist [SCRIPTING_RUNTIME_VERIFICATION.md](SCRIPTING_RUNTIME_VERIFICATION.md), user-confirmed passed 2026-11-28

**UI System v1 is complete and Windows Editor-verified.** UI Canvas/Panel/Text/Button authoring, serialization, Inspector properties, aspect-preserving layout, Editor viewport preview, viewport-aware pointer routing, pointer capture, click generation and guarded runtime Component callback dispatch are implemented. Windows CI #225–#231 passed, including end-to-end callback coverage and rejection of invalid click targets. The user confirmed the final Windows Editor verification passed.

**Multiple Colliders per Entity is complete.** Model, serialization/migration, runtime/query filtering, Entity-pair contact aggregation, Inspector editing and multi-shape Debug Overlay passed their respective Windows CI runs (#135, #151, #155, #164, #169, #170). The user confirmed the Windows Editor checklist passed on 2026-11-27, including Editor launch/layout, Entity and Transform editing, duplicate/delete, PhysicsBody2D Inspector add/edit/remove, ColliderSet2D editing, Physics Debug Overlay, save/reopen persistence, and Play/Stop behavior.

**Audio Runtime is complete and Windows Editor-verified.** The miniaudio 0.11.26 runtime facade, Application/Editor audio lifecycle, device-less generated-WAV tests, serializable `AudioSource2D`, typed Inspector properties and safe Audio-asset picker, Scene asset-resolution/playback lifecycle, runtime Play/Stop controls, safe Scene move/Stop lifetime, and Editor Asset Browser preview are implemented. Windows CI #219 passed. Automated coverage includes unavailable/uninitialized devices, missing dependencies/assets, inactive/disabled sources, invalid volume, wrong asset types and hand-edited traversal metadata. The final Windows Editor checklist in [AUDIO_RUNTIME_VERIFICATION.md](AUDIO_RUNTIME_VERIFICATION.md) was user-confirmed passed. Sprite Animation is complete (CI #199 Success and user-confirmed checks passed). Physics Joints automated tests passed CI #191 and final Windows Editor verification was user-confirmed passed.

### Scripting language policy
- [x] C++20 is the primary and first-class language for Engine, Editor and native game code
- [x] Additional languages may be supported through optional embedded runtimes bundled/managed by EMBER; end users should not need separate Extension or runtime installation
- [x] Keep the host API language-neutral and VM implementation details private
- [x] Evaluate Lua, Wren, ChaiScript and AngelScript; select Lua 5.5.1 as first optional backend after reviewing embedding model, portability, license and C++ integration
- [ ] C++ native game-code build workflow and optional language workflows

### Scripting foundation and Lua backend — implementation complete (Windows CI passed)
- [x] Language-neutral ScriptRuntime interface and opaque ScriptInstanceHandle; VM pointers remain private
- [x] Serializable ScriptComponent, ComponentRegistry registration and typed Inspector assignment
- [x] Scene lifecycle integration: runtime initialization, per-Entity instance ownership, OnCreate/OnUpdate/OnDestroy, fault isolation and diagnostics (CI run 46091385853 Success)
- [x] Script Asset import, Asset Browser listing/filter and Editor assignment workflow (CI run 46092542143 Success)
- [x] Language-aware Script metadata: optional `script_language` identifier; legacy sidecars remain compatible; `.lua` imports are tagged `lua`; non-Script assets cannot declare a language
- [x] Lua 5.5.1 static embedded backend with per-instance VM state and Editor Play Mode integration
- [x] Minimal Entity/Transform/Input API without exposing Lua types through public Engine interfaces
- [x] Runtime limits and sandbox hardening: memory/instruction budgets, protected initialization, budget enforcement through pcall/xpcall, text-only load and no string.dump
- [x] Automated lifecycle, transform/input, syntax-error, isolation, language-mismatch and sandbox tests (Windows CI run 46097066791 Success)
- [x] Combined Windows Editor verification for Lua Play Mode and Input Action Mapping, including Script Diagnostics, source validation/save/reload and unsaved-work protection (user-confirmed passed 2026-11-28; Windows CI #288 Success)

See [SCRIPTING_DESIGN.md](SCRIPTING_DESIGN.md) for the C++-first language policy, candidate evaluation, selected Lua version, backend boundaries and deferred decisions.

## 5. Development rules
1. Work on `develop` only. Never merge to `main` without explicit approval.
2. Inspect latest `develop` HEAD before every implementation change.
3. Keep milestones small, buildable and testable.
4. After a milestone, update this file and [ROADMAP.md](ROADMAP.md); update [ARCHITECTURE.md](ARCHITECTURE.md) when behavior/ownership changes.
5. Never report CI passed until the workflow is completed with `conclusion: success`.
6. Distinguish CI build/tests from interactive runtime verification.
7. If CI fails, inspect logs, fix the root cause, and wait for a successful rerun before closing the milestone.
8. Defer manual Windows Editor testing until the active milestone is complete; run automated CI throughout development.

## 6. Recent milestone log

| 2026-11-29 | [Theme System v1, `a9c8053`, CI #12](https://github.com/jonjud/ember/actions/runs/46223608000) | Success; Windows Debug and Release Configure/Build/Engine Tests passed. Shared Dark/Light palette tokens now style Editor panels, Inspector, Hierarchy, accents, semantic diagnostics and viewport. Manual visual verification remains pending. |
| 2026-11-29 | [Theme persistence and exchange v1, `c613715`, CI run 46228187551](https://github.com/jonjud/ember/actions/runs/46228187551) | Success; Debug + Release passed. Built-in theme preference persistence and validated `.embertheme` import/export are wired into the Editor. |
| 2026-11-29 | [Persist imported custom themes, `b7553e1`, CI run 46229517980](https://github.com/jonjud/ember/actions/runs/46229517980) | Success; Debug + Release passed. The Editor stores a stable per-user copy of the imported theme, restores it on startup, and falls back to Dark with a warning if the stored file is missing or invalid. |

| 2026-11-29 | [Undo/Redo saved-position tracking, `92df060`, CI #398](https://github.com/jonjud/ember/actions/runs/46213863485) | Success; Windows Debug and Release Configure/Build/Engine Tests passed. History now tracks the exact saved cursor position across Undo/Redo, redo-branch replacement, history eviction and oversized snapshots. |
| 2026-11-29 | [Flush pending Inspector transactions, `444c4e4`, CI #397](https://github.com/jonjud/ember/actions/runs/46212213837) | Success; pending continuous Inspector edits are committed before Undo/Redo, Play Mode and Save. |


| 2026-11-28 | [Engine Logger API, `2d05980`, CI #303](https://github.com/jonjud/ember/actions/runs/46117251072) | Success; bounded thread-safe Logger and automated tests |
| 2026-11-28 | [Editor Log Window, `a1533a7`, CI #304](https://github.com/jonjud/ember/actions/runs/46117795488) | Success; Windows build and engine tests passed |
| 2026-11-28 | [Logger sinks and Scene diagnostics, `0057a6b`, CI #315](https://github.com/jonjud/ember/actions/runs/46130841060) | Success; Console/File sinks and Physics/Audio/Scripting diagnostic forwarding verified |
| 2026-11-28 | [Log filters, `2ddf473`, CI #317](https://github.com/jonjud/ember/actions/runs/46131695550) | Success; severity and text filtering in the Editor Log Window |
| 2026-11-28 | [Log rotation and runtime separation, `25b8fc2`, CI #318](https://github.com/jonjud/ember/actions/runs/46132259115) | Success; per-user logs, bounded rotation and separate Editor/runtime output |
| 2026-11-28 | [Standalone runtime, exporter, DLL manifest and Editor export UI, CI #320–#329](https://github.com/jonjud/ember/actions/runs/46146571294) | Success; Windows build and all automated engine/exporter tests passed; manual export-and-run verification remains pending |
| 2026-11-28 | [Project Templates, CI #332–#336](https://github.com/jonjud/ember/actions/runs/46149415103) | Success; Blank 2D, 2D Starter, default movement bindings and Editor New Project workflow pass automated tests |


| Date | Commit / CI | Result |
|---|---|---|
| 2026-11-27 | [PhysicsWorld wrapper, CI #100](https://github.com/jonjud/ember/actions/runs/45925546626) | Success |
| 2026-11-27 | [Physics component config types, CI #101](https://github.com/jonjud/ember/actions/runs/45929634947) | Success |
| 2026-11-27 | [Physics registration/Inspector, CI #103](https://github.com/jonjud/ember/actions/runs/45933429501) | Success |
| 2026-11-27 | [Scene Physics Runtime Integration, CI #109](https://github.com/jonjud/ember/actions/runs/45935434409) | Success |
| 2026-11-27 | [Physics Debug Overlay, CI #113](https://github.com/jonjud/ember/actions/runs/45937028116) | Success |
| 2026-11-27 | [Scene Contact Event API, CI run 45939999840](https://github.com/jonjud/ember/actions/runs/45939999840) | Success |
| 2026-11-27 | [Raycast and Overlap Query API, CI run 45941862568](https://github.com/jonjud/ember/actions/runs/45941862568) | Success |
| 2026-11-27 | [Query filter and sensor coverage, CI run 45945132511](https://github.com/jonjud/ember/actions/runs/45945132511) | Success |
| 2026-11-27 | [Multi-collider Inspector editing, CI #169](https://github.com/jonjud/ember/actions/runs/45959345669) | Success |
| 2026-11-27 | [Multi-collider Physics Debug Overlay, CI #174](https://github.com/jonjud/ember/actions/runs/45961198358) | Success |
| 2026-11-27 | [Multi-collider docs and verification checklist, CI #175–#178](https://github.com/jonjud/ember/actions/runs/45962148407) | Success |
| 2026-11-27 | [Physics Joint API and lifetime tests, `d8a7061`](https://github.com/jonjud/ember/commit/d8a7061143ea6c1246dd5573713ae1ae1f7db9f5) | Committed; CI status not yet confirmed |
| 2026-11-27 | Windows Editor manual verification | User-confirmed PASS: Editor launch/layout, Entity/Transform, duplicate/delete, PhysicsBody2D Inspector, ColliderSet2D, Debug Overlay, persistence, Play/Stop |
| 2026-11-27 | [Audio runtime controls and edge-case tests, `a5b23a3`, CI #219](https://github.com/jonjud/ember/actions/runs/46003199338) | Success; final Editor verification checklist prepared |
| 2026-11-27 | [UI Button click dispatch, `9e2c969`, CI #225](https://github.com/jonjud/ember/actions/runs/46011291135) | Success; runtime Component callback dispatch and initial Editor verification checklist prepared |
| 2026-11-27 | [UI callback integration tests, `0320a08`, CI #226](https://github.com/jonjud/ember/actions/runs/46013967857) | Success |
| 2026-11-27 | [Viewport-aware UI input, `600f407`, CI #227](https://github.com/jonjud/ember/actions/runs/46014213385) | Success |
| 2026-11-27 | [UI status/roadmap refresh, CI #228](https://github.com/jonjud/ember/actions/runs/46014412490) | Success |
| 2026-11-27 | [Guard UI click dispatch, `79c6ab9`, CI #229](https://github.com/jonjud/ember/actions/runs/46015014246) | Success |
| 2026-11-27 | [Test non-Button click rejection, `663d9df`, CI #230](https://github.com/jonjud/ember/actions/runs/46015090528) | Success |
| 2026-11-27 | [Docs refresh, `10ab998` and `4a80448`, CI #232/#233](https://github.com/jonjud/ember/actions/runs/46018916409) | Success |
| 2026-11-27 | Combined Windows Editor verification: UI System v1, Audio Runtime, Physics Joints | User-confirmed PASS |
| 2026-11-28 | [SDL3 runtime staging fix, `e92fe90`, CI run 46081947029](https://github.com/jonjud/ember/actions/runs/46081947029) | Success; all build/tests passed; Input Action Mapping Editor verification checklist prepared |
| 2026-11-28 | [Scene scripting lifecycle + SDL3 runtime staging, `25f613d`, CI run 46091385853](https://github.com/jonjud/ember/actions/runs/46091385853) | Success; Scene script lifecycle automated tests passed |
| 2026-11-28 | [Language-neutral Script Asset import and Editor assignment, `cd36dd1`, CI run 46092542143](https://github.com/jonjud/ember/actions/runs/46092542143) | Success; Script metadata/import tests and Editor build passed |
| 2026-11-28 | [Lua backend + language-tagged Script Assets, `41f5ac3`, CI run 46097066791](https://github.com/jonjud/ember/actions/runs/46097066791) | Success; Lua runtime, Editor Play Mode integration, script language tagging and automated sandbox/lifecycle tests passed |
| 2026-11-28 | [Script Source Editor external-change guard, `1089bd1`, CI run 46104170651](https://github.com/jonjud/ember/actions/runs/46104170651) | Success; external edits are detected before save, clean buffers can safely reload from disk, and Editor build/tests passed |
| 2026-11-28 | [Failure-safe Script Source Editor file I/O, `c6f3c54`, CI run 46105718716](https://github.com/jonjud/ember/actions/runs/46105718716) | Success; reload preserves the in-memory buffer on read failure and save uses atomic replacement |
| 2026-11-28 | [Bound external Script Source conflict reads, `3416971`, CI #285](https://github.com/jonjud/ember/actions/runs/46110556033) | Success; conflict comparison is capped at 64 KiB and detects file growth during the read |
| 2026-11-28 | [Editor Scene Undo/Redo, `f552c93`, CI #46156677787](https://github.com/jonjud/ember/actions/runs/46156677787) | Success; Debug and Release passed. Bounded serialized snapshots, in-memory Scene restore, Edit menu and keyboard shortcuts |
| 2026-11-28 | [Editor multi-selection foundation, `92e73f1`, CI #46157659408](https://github.com/jonjud/ember/actions/runs/46157659408) | Success; Debug and Release passed. Ctrl/Shift selection, Select All, multi-Entity Duplicate/Delete and selection-aware Inspector |
| 2026-11-28 | [Multi-edit Inspector, `440c729`, CI #388](https://github.com/jonjud/ember/actions/runs/46166314445) | Success; Debug and Release build/tests passed. Shared properties/mixed values, atomic multi-edit, Component add/remove with Play Mode guards, and Audio/Script asset references |
| 2026-11-28 | [Parent/Child Scene Hierarchy, `c92306b`, CI #46160846388](https://github.com/jonjud/ember/actions/runs/46160846388) | Success; Debug and Release passed. Validated parent links, cycle prevention, drag/drop reparenting, keep-world transforms, Runtime/Editor/Physics world transforms and serialization |

---

**Handoff:** Latest code HEAD is `7f3ba1a835483ea90431753d43ea512e5a5b6395` on `develop`. Editor workspace hardening includes the SDL dialog-result queue, Studio Branding popup lifetime fix, bundled Noto Sans Thai OFL font with DPI scaling, pinned ImGui docking, DockSpace/Reset Layout, bottom status bar, expanded theme colors/spacing, backward-compatible .embertheme import and unified Console tabs. Windows CI [46234817544](https://github.com/jonjud/ember/actions/runs/46234817544) and DPI-change follow-up [46235011269](https://github.com/jonjud/ember/actions/runs/46235011269) both passed Debug + Release. See `docs/EDITOR_WORKSPACE.md`. Visual verification of docking, Thai glyphs and moving the Editor between different-DPI displays remains pending. Next strategic work is Phase 7 — EMBER Knowledge Hub: detailed version-aware docs, integrated searchable Documentation Center, contextual help, source/API cross-links, runnable examples and compiler-aware Code Relationship Graph. Keep C++20 primary, Lua optional, work on `develop`, and never merge to `main` without explicit approval.

| 2026-11-29 | [Multi-edit setter rollback, `9062fba`, CI #392](https://github.com/jonjud/ember/actions/runs/46169076906) | Success; Debug and Release passed. Failed or throwing setters now trigger rollback including the component that failed after partial mutation. |

| 2026-11-29 | [Inspector transition-boundary flush, `42917fa`, CI #400](https://github.com/jonjud/ember/actions/runs/46214645653) | Success; Debug and Release Configure/Build/Engine Tests passed. Flushes pending Inspector edits before Open Project, New Scene, Load Scene and Exit guards. |
| 2026-11-29 | [Editor Undo/Redo status refresh, `c7881be`, CI #399](https://github.com/jonjud/ember/actions/runs/46214606324) | Success; Debug and Release build/tests passed. |

| 2026-11-29 | [Multi-edit duplicate target hardening, `ea84f9e`, CI #402](https://github.com/jonjud/ember/actions/runs/46215852793) | Success; Debug and Release Configure/Build/Engine Tests passed. Add/remove normalize repeated Entity pointers and regression tests cover duplicate selections. |
| 2026-11-29 | [Editor transition safeguards documentation, `ed4be70`, CI #401](https://github.com/jonjud/ember/actions/runs/46215764440) | Success; Debug and Release build/tests passed. |

| 2026-11-29 | [Component ownership hardening, `6d95ace`, CI #404](https://github.com/jonjud/ember/actions/runs/46218049206) | Success; Windows Debug and Release Configure/Build/Engine Tests passed. Removed mutable `GetComponents()` collection access, added guarded capacity reservation and compile-time regression coverage. |

| 2026-11-29 | [Scene lifecycle callback mutation guards, `aa0b617`](https://github.com/jonjud/ember/commit/aa0b617a369cb7a0a14abac38bf450dc77ff83a5) | Added regression coverage for rejected Entity/Component structural mutations during `OnCreate`, `OnUpdate` and `OnDestroy`. CI #406 hit GitHub `startup_failure` before creating jobs; rerun via a fresh workflow trigger is pending. |

| 2026-11-29 | [Scene lifecycle reentrancy and deferred teardown, `56ed856` + `b2f6f5d`, validated by EMBER Windows CI #5](https://github.com/jonjud/ember/actions/runs/46221074695) | Success; Debug and Release passed. Lifecycle callbacks now safely defer Stop/Clear, reject structural mutation while running, and guard recursive or invalid Scene transitions. |
| 2026-11-29 | [Windows CI FetchContent cache isolation, `ed96fb3`, CI #5](https://github.com/jonjud/ember/actions/runs/46221074695) | Success; cache is restricted to downloaded source trees so generator-specific CMake state is not reused across runner configurations. |


| 2026-11-29 | [SDL3 base path type fix, `e91ec29`, CI run 46231114487](https://github.com/jonjud/ember/actions/runs/46231114487) | Success; Windows Debug and Release passed after correcting the SDL3 `SDL_GetBasePath()` return type. |

| 2026-11-29 | Studio Branding Authoring v1 | Editor dialog provides brand name, Dark/Light default and RGBA accent editing, validation, and atomic JSON save/export. Manual visual verification pending until user confirmation. |

| 2026-11-29 | [Studio Branding Authoring v1, `9dd6ed5`, CI run 46231936127](https://github.com/jonjud/ember/actions/runs/46231936127) | Success; Windows Debug and Release passed. Editor-side branding authoring, validation and atomic JSON export are implemented; visual verification remains pending. |

| 2026-11-29 | [Editor workspace hardening, `7f3ba1a`, CI run 46235011269](https://github.com/jonjud/ember/actions/runs/46235011269) | Success; Windows Debug + Release passed. Includes DPI-change font scaling follow-up. |

| 2026-11-29 | [Markdown Renderer v1, `b419a25`, CI run 46242823036](https://github.com/jonjud/ember/actions/runs/46242823036) | Success; Windows Debug + Release passed. Added Markdown tables, safe links/images, inline code and basic syntax highlighting. |

| 2026-11-29 | Documentation navigation taxonomy | Catalog sections and grouped Editor navigation implemented; empty planned sections remain visible, and verification checklists are separate. |


| 2026-11-29 | [Documentation source/API cross-links, `99f3fe2`](https://github.com/jonjud/ember/commit/99f3fe2b50ddd761486d7fa8724605d15a1747d8) | Added validated source symbol metadata for Architecture, Physics, Audio and Scripting pages; Editor links open exact GitHub source lines, and public headers point back to stable documentation topic IDs. Windows CI pending. |


| 2026-11-29 | [Knowledge Hub source-link test fixture fix](https://github.com/jonjud/ember/commit/5d51448ff9d09b577af7bc632e1e524826374d58) | Removed the matching versioned test catalog before validating fallback-catalog source links; CI rerun pending. |


| 2026-11-29 | Offline Documentation Distribution and Override | Added CMake install layout for Editor/docs/fonts and `EMBER_DOCUMENTATION_PATH` candidate priority with validated fallback; Windows CI pending. |


| 2026-11-29 | [Offline documentation distribution and local override, c4c809f, CI run 46251637643](https://github.com/jonjud/ember/actions/runs/46251637643) | Success; Windows Debug and Release Configure/Build/Engine Tests passed. Installed Editor, offline documentation and Thai font share one install layout; EMBER_DOCUMENTATION_PATH supports validated local overrides with safe fallback. |
| 2026-11-29 | Knowledge Hub beginner documentation refresh | Updated Play Mode instructions for named Input Actions and Lua; added the first 2D project walkthrough for Blank 2D / 2D Starter templates and registered it in the versioned catalog. |

**Latest handoff:** Documentation bundle distribution is validated by Windows Debug + Release CI. The Knowledge Hub now includes a current Play Mode guide and a first-project 2D walkthrough. Next Phase 7 slice: design and implement the Code Relationship Graph in small compiler-aware steps, keeping uncertain text-derived links clearly labeled. Continue on develop; C++20 remains primary, Lua optional, and do not merge to main without explicit approval.


| 2026-11-29 | [Code Relationship Graph compiler database foundation, `b8e46de`, CI run 46254035808](https://github.com/jonjud/ember/commit/b8e46ded581e3cc864f5c8be84da02421734df01) | Initial CI failed because the test fixture used a POSIX `/tmp` absolute path on Windows. Fixed the fixture to generate platform-native absolute paths; follow-up commit [`eeb4e84`](https://github.com/jonjud/ember/commit/eeb4e848ac71c5b442ba100889e91775a9e7b3b4) passed Windows Debug + Release, including Configure, Build and engine tests (run [46255002122](https://github.com/jonjud/ember/actions/runs/46255002122)). Loader remains strict metadata ingestion; AST semantic indexing is not implemented yet. |

**Latest handoff:** Code Relationship Graph foundation is CI-validated: `compile_commands.json` is loaded as compiler metadata only. Next: evaluate Clang tooling integration options and dependency/build impact before implementing AST-backed indexing. EMBER Art Studio is now an approved planned Editor subsystem; begin with a scoped architecture/design slice before pixel-canvas implementation. Continue on `develop`; C++20 primary, Lua optional, and never merge to `main` without explicit approval.


## 2026-11-29 — Code Relationship Graph tooling decision

- Evaluated compiler-aware indexing options. Preferred first prototype: run external `clangd` over LSP, isolated behind an Editor-side adapter; do not add LLVM/Clang to the Engine build or runtime.
- Rationale: clangd consumes compilation databases and maintains a background project index; LSP call hierarchy can supply incoming/outgoing call edges from known symbols. However, LSP is query-oriented and asynchronous indexing can be partial, so coverage/provenance must be explicit.
- Prototype must validate call hierarchy, overloads, declaration/definition identity, Windows Visual Studio compilation-database generation, missing-tool/timeout/partial-index behavior before any production commitment.
- Official references: [clangd index design](https://clangd.llvm.org/design/indexing.html), [clangd configuration](https://clangd.llvm.org/config), [LSP 3.17 Call Hierarchy](https://github.com/microsoft/language-server-protocol/blob/gh-pages/_specifications/lsp/3.17/language/callHierarchy.md).
- Next implementation slice: a small Editor-side clangd process/LSP capability probe and fixture-based integration test; keep it optional and avoid changing runtime dependencies.


## 2026-11-29 — LSP transport foundation

- Added an Editor-side, transport-independent LSP message codec. It frames JSON-RPC messages using byte-accurate Content-Length, incrementally accepts partial input, decodes multiple messages per chunk, bounds header/body sizes, and rejects malformed headers or non-object JSON payloads.
- Added dedicated automated tests for fragmented/coalesced frames, optional headers, malformed lengths/JSON, body limits and reset/recovery.
- This does not launch clangd, communicate with a process, or claim symbol/call indexing. Next slice is optional process lifecycle and initialize/capability negotiation.


| 2026-11-29 | LSP process adapter and handshake fixture | Added portable child-process stdio adapter, bounded shutdown and fake-server initialize/capability test. Windows CI pending. |


| 2026-11-29 | [LSP process adapter and Windows binary-mode fixture, `de6fbcb`, CI run 46263455562](https://github.com/jonjud/ember/actions/runs/46263455562) | Success; Windows Debug + Release passed. Fake LSP server now uses binary stdio to preserve byte-accurate Content-Length framing. |
| 2026-11-29 | Optional clangd discovery | Added `EMBER_CLANGD_PATH` explicit executable/directory override, PATH discovery and Editor diagnostic logging. Missing clangd remains non-fatal; dedicated discovery tests added. CI pending. |

**Latest handoff:** LSP codec, child-process handshake and optional clangd discovery are CI-validated (Windows Debug + Release; discovery run [46264409365](https://github.com/jonjud/ember/actions/runs/46264409365)). Editor Project Settings exposes and persists an optional project-level clangd path; environment override takes precedence, followed by project setting and PATH. Windows CI run [46265539519](https://github.com/jonjud/ember/actions/runs/46265539519) passed Debug + Release. The next slice adds project-relative compilation database selection and validation; CI pending.

| 2026-11-29 | Editor Project Settings: optional clangd path override | Added UI for viewing discovered clangd and saving a project-level executable/folder override; project schema v3 migrates v1/v2 files. Windows CI run 46265539519 passed Debug + Release. |
| 2026-11-29 | Compilation database selection | Added project-relative compile_commands.json path persistence and Editor validation of translation-unit entries. Project schema v4 migrates v1-v3. CI pending. |

## 2026-11-29 — Call hierarchy API validated

- Added asynchronous LSP prepare/incoming/outgoing call-hierarchy requests and capability detection to the optional clangd session.
- Fake LSP integration fixture validates the request/response flow and source-range-bearing relationships.
- Windows Debug + Release CI run [46280274489](https://github.com/jonjud/ember/actions/runs/46280274489) passed.
- Next slice: Editor-only graph data model with stable symbol identity, source ranges, directed call edges, provenance and explicit partial/complete coverage. No graph visualization exists yet.

| 2026-11-29 | [Code Relationship Graph Explorer model-link fix, `74ab931`, CI run 46285782852](https://github.com/jonjud/ember/actions/runs/46285782852) | Success; Windows Debug and Release passed. Added `CodeGraphDataModel.cpp` to the Editor target after the initial Explorer commit exposed a linker omission. |


| 2026-11-30 | [Graph Canvas pan/zoom, `2acf41e`, CI run 46288251018](https://github.com/jonjud/ember/actions/runs/46288251018) | Success; Windows Debug and Release passed. Added cursor-anchored wheel zoom, middle-mouse pan, zoom buttons and Reset View. |



| 2026-11-30 | Code Relationship Graph LSP framing regression | Added a fake-clangd scenario that sends a malformed LSP header while an incoming-call request is pending; verifies session failure and explicit completion of the pending query. Windows Debug + Release CI validation pending. |


| 2026-11-30 | Optional real-clangd integration test | Added `ember_clangd_integration_tests`: discovers external clangd via `EMBER_CLANGD_PATH`/PATH, opens a temporary C++ fixture, validates LSP initialization and caller → callee outgoing-call resolution. Returns CTest skip code 77 when clangd is absent; no Engine/runtime dependency added. Windows Debug + Release CI pending. |

**Current handoff:** The LSP adapter now negotiates work-done progress tokens and reports background indexing state; the Editor can cancel by stopping the optional clangd process. A separate real-clangd integration test is now in place, but its interoperability assertion is only exercised on hosts where clangd is installed. Next after CI: verify whether the current runner executes or skips it, then continue semantic graph coverage (declaration/definition identity, overloads, inheritance, include/dependency and composition/ownership edges). Keep C++20 primary, Lua optional, work on `develop`, and do not merge to `main` without explicit approval.
