# Top-down Arena — Guided Walkthrough

This guide walks through the [Top-down Arena sample project](../examples/topdown-arena/README.md). It assumes an EMBER 0.1.0 Editor build.

## 1. Open and inspect

1. Open `examples/topdown-arena/project.emberproject`.
2. Open `scenes/main.emberscene`.
3. Inspect Player, Target and the four arena wall Entities.
4. Select Player and inspect Transform and Render settings.

## 2. Attach gameplay scripts

Attach a Script component to Player and assign `assets/scripts/player.lua`. Attach another to Target and assign `assets/scripts/target.lua`. Each Lua source has a matching `.lua.emberasset` sidecar with a stable ID, project-relative source path and `lua` language.

## 3. Configure physics

Add these components through the Inspector:

- Player: Dynamic Physics Body 2D + Collider Set 2D with a box shape.
- Target: Static Physics Body 2D + Collider Set 2D with a box shape.
- Four walls: Static Physics Body 2D + Collider Set 2D with box shapes.

Save the Scene after adding the components. The starter Scene deliberately avoids generic Component serialization so it can be opened without requiring a component registry migration.

## 4. Understand movement

`player.lua` reads named Input Actions rather than raw keyboard keys. It normalizes the direction vector so diagonal movement is not faster, then multiplies by `delta_seconds` to keep movement independent of frame rate.

## 5. Query nearby Entities

`target.lua` demonstrates `physics.overlap_aabb`. The query returns sorted Entity IDs. Each ID is resolved using `scene.find_entity`, which returns a safe facade rather than a C++ pointer or Component reference.

Try changing `QUERY_HALF_SIZE`, moving the Target and watching Script Diagnostics.

## 6. Add an audio-enabled UI Button

1. Create a Canvas and Button.
2. Attach a Script component to the same Entity as the Button and assign `assets/scripts/start_button.lua`.
3. Add an AudioSource2D to that Entity.
4. Import an audio file and assign it to the AudioSource.
5. Ensure the Button is enabled and interactable, then enter Play Mode and click it.

The Scene validates the click and dispatches `OnUIButtonClicked()` through the language-neutral ScriptRuntime. With no assigned audio source, audio operations safely return false.

## 7. Acceptance checklist

- [ ] Project opens without configuration diagnostics.
- [ ] Startup Scene loads with six expected Entities.
- [ ] Player moves in four directions with normalized diagonal speed.
- [ ] Player collides with arena walls.
- [ ] Target overlap query reports nearby Entity IDs.
- [ ] UI Button click reaches the same-Entity Lua callback.
- [ ] AudioSource plays and stops an imported sound on a machine with an output device.
- [ ] Script errors are visible and isolated.
- [ ] Project exports and launches in the standalone runtime.

The final export and interactive checks belong to Task 3 Slice 5. Automated sample validation does not replace them.
