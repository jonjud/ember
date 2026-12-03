# Lua Gameplay API Reference

This page documents the Lua surface currently provided by EMBER 0.1.0. Scripts run per Entity through the language-neutral ScriptRuntime boundary.

## Lifecycle callbacks

```lua
function OnCreate()
    log.info("Entity initialized")
end

function OnUpdate(delta_seconds)
    -- Called once per Scene update for this script instance.
end

function OnUIButtonClicked()
    -- Called when an enabled, interactable Button on this same Entity is clicked.
end

function OnDestroy()
    -- Called while the owning Scene is stopping.
end
```

A Lua error faults only the affected script instance. Other scripts continue running. Existing source-size, memory and instruction budgets remain active.

## Current Entity

The global `entity` table represents the Entity that owns the current ScriptComponent.

| Function / field | Behavior |
|---|---|
| `entity.id` | Read-only numeric Entity ID. |
| `entity.name` | Name snapshot at instance creation. |
| `entity.get_name()` | Current Entity name. |
| `entity.get_position()` | Returns world-space x, y in Engine world units (pixels). |
| `entity.set_position(x, y)` | Sets world-space position in pixels. |
| `entity.get_local_position()` | Returns local-space x, y in pixels. |
| `entity.set_local_position(x, y)` | Sets local-space position in pixels. |
| `entity.get_rotation()` / `set_rotation(radians)` | Gets/sets local rotation in radians. |
| `entity.get_scale()` / `set_scale(x, y)` | Gets/sets local dimensionless scale. |
| `entity.get_parent()` | Returns a safe Entity facade or nil. |
| `entity.get_child_count()` | Returns the number of direct children. |
| `entity.get_child(index)` | Returns a child facade using one-based indexing, or nil. |

Entity facades contain stable IDs and validate the target against the active Scene for each operation. They are not C++ pointers and do not expose Component storage or structural mutation.

## Scene lookup

```lua
local other = scene.find_entity(42)
if other ~= nil then
    log.info("Found " .. other:get_name())
end
```

`scene.find_entity(id)` returns a safe facade or nil. The facade supports identity, name and hierarchy reads; it does not provide arbitrary access to another Entity's Components or Transform.

## Time

- `time.delta_seconds`: delta for the callback currently executing.
- `time.elapsed_seconds`: elapsed active Scene time.

The `OnUpdate(delta_seconds)` argument remains the preferred explicit delta for movement calculations.

## Input Actions

```lua
if input.is_down("MoveLeft") then
    -- held this frame
end
if input.was_pressed("Interact") then
    -- pressed edge
end
if input.was_released("Interact") then
    -- released edge
end
```

Names refer to the project's Input Actions, not raw keyboard keys. The Top-down Arena project configures MoveLeft/Right/Up/Down and Interact by default.

## Physics queries

All coordinates and distances use Engine world units (pixels). The host delegates to Scene query APIs; Box2D handles and pointers are never exposed.

```lua
local hit = physics.raycast_closest(320, 240, 1, 0, 260)
if hit ~= nil then
    log.info("Hit Entity " .. tostring(hit.entity_id))
    log.info("Hit at " .. tostring(hit.point_x) .. ", " .. tostring(hit.point_y))
end

local ids = physics.overlap_aabb(200, 150, 440, 330)
for index = 1, #ids do
    log.info("Overlapping Entity " .. tostring(ids[index]))
end
```

Raycast direction is normalized by the host. A zero or non-finite direction and non-positive distance are rejected. A hit is a copied snapshot table with `entity_id`, `point_x`, `point_y`, `normal_x`, `normal_y` and `fraction`; no hit returns nil. AABB results are a dense one-based array of unique Entity IDs in deterministic order. Bounds must be finite and ordered.

## AudioSource

```lua
if audio.is_playing() then
    audio.stop()
else
    audio.play()
end
```

These functions operate only on the AudioSource2D already attached to the current Entity. They return a boolean result. Import and assign audio through the Editor; Lua cannot load arbitrary file paths or access raw audio handles.

## UI Button callback bridge

Attach a ScriptComponent to the same Entity as an enabled, interactable UIButton2D:

```lua
function OnUIButtonClicked()
    log.info("Button clicked")
    audio.play()
end
```

The Scene validates the click and dispatches the callback through the language-neutral runtime. Callback faults are isolated. Lua cannot create or reparent UI components or mutate the UI tree.

## Coordinate and safety summary

- World position and physics query coordinates: pixels.
- Local position: pixels.
- Rotation: local radians.
- Scale: local, dimensionless.
- Entity facades: ID-backed and revalidated on each call.
- No raw pointers, Box2D handles, filesystem/process APIs or structural Entity/Component mutation.
