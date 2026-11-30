# Task 4 — Rendering Origin and Pivot Design

## Status

**Proposal for maintainer review; implementation is intentionally blocked pending approval.**

Repository baseline: Task 9 Lua runtime is merged to `develop` in `0a4d7741d6fa210e2f8384dfcfe6b87aa459fae1`.

## Verified current behavior

- `RenderComponent2D` has no sorting order, flip flags, or pivot.
- The current rectangle/sprite draw path treats `Transform2D.position` as the top-left anchor and computes the visual center as `position + size * scale / 2`; rotated geometry is built around that center.
- `Scene::BuildPhysicsWorld` maps the Entity world position directly to the Box2D body origin. Collider offsets are authored relative to that body origin.
- Consequently, a default collider centered at body origin is located at the sprite's top-left, not its visual center.
- Renderer2D reports initialization, texture-load and draw-path errors through `std::cerr`, bypassing the Editor Console Logger.

Relevant source: `RenderComponent2D.hpp`, `Renderer2D.cpp`, and `Scene.cpp` (`BuildPhysicsWorld`).

## Decision requested

**Recommend Option A: preserve the existing top-left Transform2D position and add a normalized RenderComponent2D pivot.**

This is the least disruptive option for existing projects and gameplay code: `Transform2D.position` keeps its established meaning rather than changing for every Entity, while new renderable Entities can use a center pivot so their visual and physics origins agree by default.

### Option A — top-left anchor plus explicit pivot (recommended)

- Keep `Transform2D.position` as the top-left anchor in the Entity's parent-local coordinate system.
- Add `RenderComponent2D::pivot`, a normalized coordinate within the unflipped visual bounds. `(0,0)` is top-left, `(0.5,0.5)` is center, and `(1,1)` is bottom-right.
- Existing serialized components that do not contain a pivot load with `(0,0)`. This preserves the old body-origin convention and avoids silently relocating legacy physics bodies.
- Newly created render components default to `(0.5,0.5)`. The shared visual/physics origin for a new default sprite is therefore its center.
- Compute the pivot in world space from the Entity world transform, visual size, scale and rotation. Renderer geometry, viewport picking, gizmo origin, physics body origin and physics debug overlay must use the same resolved pivot.
- Collider offsets remain local offsets from the resolved physics body origin. A centered default collider therefore aligns with a new default sprite without manual offsets.
- Flip changes texture sampling/UV orientation only; it must not move the pivot, bounds, collider or physics body.
- Keep the pivot independent of texture source-region/frame selection so SpriteAnimation2D frames share a stable origin.

**Compatibility detail to settle during implementation:** the old renderer rotates the rectangle around its visual center even though the stored position is top-left. The schema migration must distinguish legacy components loaded without a pivot from newly authored explicit pivots, so a legacy file keeps its exact previous draw result while new components use the selected pivot for rendering and physics. Do not silently reinterpret a legacy missing pivot as a newly authored center pivot. Add regression fixtures for rotated legacy sprites and new centered sprites before changing the draw path.

### Option B — change Transform2D.position to the visual center

- Change the global convention so Entity position is the visual/physics center.
- Migrate every legacy renderable Entity position by its rotated, scaled half-size; update collider offsets to preserve existing world-space collider placement.
- Audit child Entities, scripts reading/writing transforms, Editor gizmos, serialization, templates, physics synchronization and runtime rendering.
- This produces a simpler long-term coordinate convention but changes the meaning of Transform2D.position across the Engine and has a wider compatibility surface.

Option B is not recommended because the required global semantic change creates unnecessary risk for existing scenes and gameplay scripts.

## Proposed implementation contract (after approval)

1. Add `sortingOrder` (signed integer), `flipX` and `flipY` to `RenderComponent2D`. Old data defaults to `0/false/false`.
2. Resolve a single render/physics pivot helper from Entity world transform and RenderComponent2D. Avoid duplicating pivot math in Editor and runtime.
3. Sort visible Entities by `(sortingOrder, EntityId)` in both Editor viewport and `ember_runtime`; EntityId is the deterministic tie-breaker.
4. Apply flips to texture sampling without changing geometry, picking bounds, animation frame selection or physics.
5. Use the same pivot/bounds helper for Renderer2D, viewport picking, gizmos and physics debug overlay.
6. Expose pivot, sorting order and flip fields through registered Inspector property descriptors.
7. Inject a non-owning `Logger*` into Renderer2D. Route actionable errors to a `Renderer` category; keep expected no-op calls (for example drawing before initialization where documented) from flooding the log. Define safe behavior when no Logger is attached.
8. Preserve public Engine boundaries: no SDL renderer internals leak into Scene or Editor-facing component APIs.

## Serialization and migration

- Increment the RenderComponent2D component schema version using the existing component migration mechanism.
- Old scenes with no new fields load as `sortingOrder = 0`, `flipX = false`, `flipY = false`, and legacy pivot mode `(0,0)`.
- New Entity/component creation uses center pivot `(0.5,0.5)`; serialization writes all fields explicitly.
- Migration must not rewrite the stored Transform2D position or collider offsets for legacy files. This preserves authored world placement and physics behavior.
- Project templates must explicitly author the intended pivot. Existing template visuals and gameplay must remain unchanged; new template content should use center pivot for sprite/physics alignment.
- Save-after-load must produce stable round-trip data; loading and saving an old scene must not cause repeated migrations or drift.

## Required tests

- Old scene fixture with a visible, rotated sprite and physics collider: load/save/load preserves legacy render placement, body transform and collider world position.
- New renderable Entity defaults to center pivot; a default collider is centered on the sprite's visual center.
- Custom non-central pivot yields identical resolved origin in runtime rendering, Editor picking/gizmos and physics debug drawing.
- Flip X/Y changes texture orientation only, not bounds, pivot, collider alignment or hit testing.
- Sorting is ascending by `sortingOrder`, then ascending EntityId, and is identical in Editor and standalone runtime.
- Serialization round-trip and old component schema migration for all new fields.
- Renderer2D errors reach Logger with category `Renderer`; null Logger behavior is safe and tested.
- Existing project templates pass their current visual/runtime smoke tests.

## Scope boundary

This design note covers the decision and compatibility contract only. No runtime implementation is included in this PR. After approval, implement Task 4 in small slices with automated tests and keep the PR unmerged until Windows Debug, Windows Release and Linux Clang ASan/UBSan all pass.
