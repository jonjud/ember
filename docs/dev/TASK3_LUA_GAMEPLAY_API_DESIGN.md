# Task 3 — Expanded Lua Gameplay API and Sample Project

**Status:** Approved by the maintainer; Slices 1–3 merged ([PR #83](https://github.com/jonjud/ember/pull/83), [PR #84](https://github.com/jonjud/ember/pull/84), [PR #85](https://github.com/jonjud/ember/pull/85)); Slice 4 implementation in progress.  
**Base:** `develop` at `f0bfd3c69f77745fbd3e14b02c6c4aea89999789`  
**Related policy:** [SCRIPTING_DESIGN.md](../SCRIPTING_DESIGN.md)  
**Existing foundation:** `ScriptRuntime`, `ScriptComponent`, `Scene` lifecycle integration and the Lua 5.5.1 backend.

## 1. Goal

Turn the current minimal Lua integration into a practical 2D gameplay API that can support a small, complete sample game without exposing Lua VM types, C++ pointers, Box2D types or backend handles through public Engine interfaces.

The first sample should demonstrate the normal authoring loop:

1. Create/open a project.
2. Add Entities and existing Components in the Editor.
3. Assign Lua Script assets to Entities.
4. Configure Input Actions and Physics/Audio/UI Components.
5. Press Play and observe gameplay.
6. Read script diagnostics and modify/reload source through the existing Script Source Editor.
7. Open the same project in the standalone runtime/export path once scripting runtime packaging is verified.

This is an API and example milestone, not a promise that EMBER becomes a fully sandboxed environment for untrusted scripts. Project scripts are trusted code; existing instruction and memory limits remain defense-in-depth.

## 2. Current baseline and constraints

Already implemented:

- Language-neutral `ScriptRuntime` and opaque `ScriptInstanceHandle`.
- Serializable `ScriptComponent` with project-relative Script asset ID and enabled state.
- Per-Entity Lua 5.5.1 VM instances and `OnCreate()`, `OnUpdate(deltaSeconds)`, `OnDestroy()`.
- Entity identity/name, local/world Transform accessors and named Input Action state.
- Engine Logger-backed `log.info/warn/error` and `print`.
- Script diagnostics, source validation/editor, asset language metadata and Play Mode integration.
- Bounded source size, per-instance memory and instruction budgets, restricted standard libraries, traceback diagnostics and source cache.

Relevant Engine-owned capabilities already exist:

- `Scene`: Entity lookup, hierarchy, world transforms, raycast, AABB overlap, contact events, UI click dispatch and AudioSource playback controls.
- `PhysicsWorld`: raycast and overlap queries behind an Engine-owned facade.
- `AudioSource2D`: serializable per-Entity audio configuration.
- `InputActionState`: named Down/Pressed/Released actions.
- `UI*2D`: serializable Canvas, Panel, Text and Button components.

Constraints:

- Keep Lua types private to `LuaScriptRuntime.cpp`.
- Keep public `ScriptRuntime` language-neutral.
- Do not expose raw pointers, references, backend handles, Box2D objects or mutable component storage to Lua.
- Preserve Scene lifecycle and mutation guards. Structural Entity/Component changes must not become possible during callbacks unless a separate deferred-command design is approved.
- Use the current Engine's pixel/world-unit conventions consistently and document physics units at every API boundary.
- Preserve script fault isolation: one script error must not stop the Scene or other script instances.

## 3. Proposed API design

Use lower-case global namespaces and dot-style calls. Keep the current `entity` table as the current script owner's façade. New functions should be explicit, small and return predictable values.

### 3.1 Core context and time

Expose a read-only `time` namespace:

```lua
function OnUpdate(delta_seconds)
    -- The callback argument remains the canonical delta for this callback.
    -- time.delta_seconds is provided for helpers that do not accept an argument.
    local dt = time.delta_seconds
end
```

Proposed fields:

- `time.delta_seconds`: current callback delta, clamped by the existing Scene update policy.
- `time.elapsed_seconds`: accumulated active Scene time, reset when a Scene starts.
- No wall-clock, filesystem or process APIs.

The host updates these values immediately before each callback. They are per-Scene values, not a global clock shared across Editor and runtime processes.

### 3.2 Entity lookup and hierarchy

Keep `entity.id` and `entity.name` read-only. Add explicit methods:

```lua
local parent = entity.get_parent()
local child_count = entity.get_child_count()
local first_child = entity.get_child(1) -- one-based indexing
local target = scene.find_entity(entity_id)
```

Proposed behavior:

- `scene.find_entity(id)` returns an Entity façade or `nil`; it never returns a C++ pointer.
- `entity.get_parent()` returns a façade or `nil`.
- `entity.get_child_count()` returns an integer.
- `entity.get_child(index)` uses one-based indexing and returns a façade or `nil`.
- A façade contains only an Entity ID plus a non-owning callback context validated on every operation. It must not keep an Entity pointer across Scene structural changes.
- No name-based lookup in this first slice: names are not unique and would create ambiguous gameplay behavior.
- Entity façade operations fail with a clear Lua error if the target no longer exists or the owning Scene is no longer active.

Entity mutation remains limited to existing safe operations (name/Transform setters). Entity creation/destruction, reparenting and Component add/remove are explicitly excluded from this milestone.

### 3.3 Transform and coordinate policy

Preserve the Task 9 contract:

- `entity.get_position()` / `set_position(x, y)`: world-space, in Engine world units (pixels).
- `entity.get_local_position()` / `set_local_position(x, y)`: local-space, in Engine world units (pixels).
- Rotation is local-space radians; scale is local-space and dimensionless. World rotation/scale are not exposed because parented transform composition is not represented by this API.
- Existing deprecated colon-style compatibility remains unchanged until its announced removal release.

Add parity for safe transform fields:

```lua
local rotation = entity.get_rotation()
entity.set_rotation(rotation)
local scale_x, scale_y = entity.get_scale()
entity.set_scale(scale_x, scale_y)
```

The getter/setter pair must use the same local/world semantics as the current documented Transform contract. Do not introduce an implicit mixed coordinate system. If world rotation/scale cannot be represented correctly for parented transforms, do not expose them as world values in this slice.

### 3.4 Physics queries and contact callbacks

Expose Scene-level queries only in the first physics slice:

```lua
local hit = physics.raycast_closest(origin_x, origin_y, direction_x, direction_y, max_distance)
if hit ~= nil then
    log.info("Hit Entity " .. tostring(hit.entity_id))
end

local entities = physics.overlap_aabb(min_x, min_y, max_x, max_y)
```

Recommended contract:

- All coordinates and distances accepted by the Lua API are Engine world units (pixels); the host delegates to Scene query helpers, which convert to/from PhysicsWorld meters internally.
- Raycast direction is normalized by the host; maximum distance must be positive. Reject zero/non-finite vectors and invalid distances.
- A hit result is a copied Lua table containing `entity_id`, `point_x`, `point_y`, `normal_x`, `normal_y` and `fraction`; it is a snapshot, not a live physics object.
- AABB overlap returns a dense one-based array of Entity IDs in deterministic order.
- Existing query filters are not exposed initially. Add a small filter options table only after the basic API is proven.
- Contact callbacks `OnCollisionEnter(other_entity_id)` and `OnCollisionExit(other_entity_id)` are a follow-up slice, not part of the initial query API. They require deterministic event ordering, per-script delivery rules and tests for destruction/faulting during dispatch.
- No direct Box2D access, body handles, fixture handles, or physics-world stepping from Lua.

Before implementation, inspect Scene's current pixel-to-meter conversion and contact aggregation code. The Lua-facing contract must match those helpers rather than duplicating conversion constants.

### 3.5 Audio control

Expose controls for an AudioSource2D already attached to the target Entity:

```lua
audio.play()
audio.stop()
audio.is_playing()
```

Proposed behavior:

- These calls operate on the current script owner's AudioSource2D only, through the owning Scene's existing audio source registry.
- Return `true` on a successful operation and `false` when the Entity has no valid active source or the audio operation cannot be performed.
- Do not load arbitrary file paths from Lua. Audio assets must be imported and assigned through the Editor/asset pipeline.
- Do not expose raw AudioSoundHandle values.
- Volume and looping remain Inspector-authored configuration in the first audio slice; runtime setters can be considered later with explicit range validation.

### 3.6 UI interaction

Do not expose a general UI tree mutation API in this milestone. The first UI integration is a narrow callback bridge:

- A validated click on an enabled, interactable UIButton2D dispatches `OnUIButtonClicked()` to ScriptComponents on that same Entity.
- The callback runs through the language-neutral ScriptRuntime boundary and uses the same per-instance fault isolation as lifecycle callbacks.
- Scene stop requests are deferred until click delivery unwinds; recursive click dispatch during an update/callback is rejected.
- No Lua API can create/reparent UI components, change layout trees, or bypass the Editor's serialized UI authoring model.

```lua
function OnUIButtonClicked()
    log.info("Start button clicked")
end
```

The Scene may route an already-validated UIButton2D click to the script attached to that same Entity. The dispatch must use the existing active/interactable/enabled checks and the same per-instance fault isolation as lifecycle callbacks.

No Lua API may create/reparent UI components, change layout trees, or bypass the Editor's serialized UI authoring model.

## 4. Sample project proposal

Create `examples/LuaTopDownStarter/` as a small top-down arena sample. Keep assets simple and original; use generated/basic shapes or redistributable assets with explicit licenses.

Expected project contents:

- Project configuration and a playable Scene.
- Player Entity with Transform, PhysicsBody2D/ColliderSet2D (or the existing supported collider components), and a Lua Script asset.
- At least one target/dummy Entity to demonstrate Entity lookup and/or physics queries.
- Input Action bindings for movement and one action.
- An AudioSource2D with a bundled, licensed short sound, or a clearly documented optional audio asset if a redistributable sound is not ready.
- A Canvas/Button demonstrating `OnUIButtonClicked`, if the click-to-script bridge is included in the approved implementation scope.
- A README with exact open/run steps, expected behavior, API calls used, common mistakes and Engine version.
- An example catalog entry with stable ID, version and runnable status.

Sample gameplay should be intentionally small: move the player with named actions, query nearby targets or a raycast, trigger a simple interaction, play an assigned sound, and show a UI button callback. Avoid adding inventory, save systems, enemy AI or a large game framework merely to demonstrate the API.

The sample must be verified by opening it in the Editor and pressing Play. Automated checks should validate project/scene/script asset structure and execute the relevant Lua APIs in test fixtures. Do not label it runnable until the manual Editor workflow has been confirmed.

## 5. Delivery slices

Keep each PR small and independently testable:

1. **API contract + host context:** add callback-scoped time data, safe Entity façades, Scene lookup and hierarchy read access. Add unit tests for invalid/stale IDs, nil returns and deterministic hierarchy ordering. **Merged in PR #83.**
2. **Transform parity + physics queries:** add scale/rotation parity where semantics are correct, then raycast/AABB Lua wrappers with pixel↔meter conversion tests and malformed-input tests. **Merged in PR #84.**
3. **Audio + UI callback bridge:** add current-Entity AudioSource controls and validated UIButton click delivery. Add tests for missing/disabled sources, callback order and script fault isolation. **Merged in PR #85.**
4. **Sample project + documentation:** add the top-down sample, API reference pages and step-by-step tutorial. Validate catalog/project assets in CI and complete the manual Editor Play Mode checklist. **Merged in PR #86; manual acceptance remains open.**
5. **Export verification:** verify the sample's Lua scripts and assigned assets are present and work in the standalone exported runtime. Keep export/runtime packaging claims separate from Editor Play Mode success. **Automated package-content coverage and a manual Windows acceptance checklist are in PR #87; standalone launch remains a user-confirmed check.**

If scope or testability requires it, split any slice further. Do not combine unrelated Editor UI refactors with runtime API changes.

## 6. Acceptance criteria

- No Lua headers/types or VM pointers appear in public Engine/Editor headers.
- No C++ object pointers or mutable component collections are retained by Lua.
- All new APIs have documented argument types, units, return values, error behavior and lifecycle validity.
- Invalid, stale or missing Entity references fail safely without dereferencing freed objects.
- Physics query inputs reject NaN, infinity, zero direction and inverted AABB bounds.
- Query results are deterministic and contain copied Engine-owned values only.
- Audio calls cannot load arbitrary paths or bypass the asset pipeline.
- UI click delivery respects existing UIButton2D validation and Scene lifecycle guards.
- A failing script is isolated; other scripts and Scene updates continue.
- Tests cover API behavior, error paths, Scene stop/restart and cloned Scene/Play Mode lifetimes.
- The sample project opens and runs in the Editor; exported-runtime verification is recorded separately.
- Windows Debug, Windows Release and Linux Clang ASan + UBSan CI pass for every implementation PR.

## 7. Explicit non-goals

- Native C++ game-code build/hot-reload pipeline.
- Additional scripting languages or an Extension API.
- Arbitrary filesystem, process, network or package access from Lua.
- Runtime Entity/Component creation/destruction or structural Scene mutation from callbacks.
- Direct Box2D/miniaudio/SDL/ImGui APIs in Lua.
- A general-purpose UI scripting framework, editor debugger, breakpoints or hot reload.
- A claim that the Lua environment securely executes hostile third-party scripts.

## 8. Maintainer decisions requested

Please review and approve or revise these scope decisions before implementation:

1. **Entity access:** allow read-only Scene lookup and hierarchy traversal through validated ID-based façades; exclude runtime structural mutation.
2. **Physics:** expose raycast and AABB overlap in Engine world units; defer contact callbacks to a separate slice.
3. **Audio/UI:** allow current-Entity AudioSource play/stop/status and validated UIButton click callback; no arbitrary asset paths or UI tree mutation.
4. **Sample:** build a small top-down arena starter project as the end-to-end acceptance example.

Once approved, implementation can start with Slice 1 and retain the existing Windows Debug/Release plus Linux sanitizer CI gate.


## Post-Task 3 delivery — First Editor Tester Build

After all five Task 3 slices are complete, deliver a downloadable Windows Editor build to the maintainer for hands-on testing. This is distinct from exporting a game project with `ember_runtime`.

- Build the Editor as a Windows `.exe`.
- Stage all required DLLs, runtime libraries, assets and bundled documentation.
- Package the Editor and dependencies into a downloadable ZIP.
- Verify launch on a clean Windows machine without development tools installed.
- Provide the build with a concise tester checklist and a way to report issues.
