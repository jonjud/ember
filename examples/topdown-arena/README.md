# Top-down Arena

EMBER 0.1.0 · Experimental sample · 2D · Lua 5.5.1

A compact arena project for learning EMBER's gameplay scripting workflow. It includes a startup Scene, named movement actions, Lua source assets and a small set of gameplay examples.

> **Status: Experimental.** CI validates the project structure and documented script surface. It does not launch the graphical Editor or verify physical audio output. Complete the manual checklist before treating this sample as fully runnable.

## Open the project

1. Build or obtain an EMBER Editor build matching Engine version `0.1.0`.
2. Start EMBER Editor and choose **Open Project**.
3. Select `project.emberproject` in this folder.
4. Open `scenes/main.emberscene` if it is not selected automatically.
5. Select `Player`, add a **Script** component and assign `assets/scripts/player.lua`.
6. Select `Target`, add a **Script** component and assign `assets/scripts/target.lua`.
7. Add a Dynamic Physics Body 2D and Collider Set 2D with a box shape to Player.
8. Add Static Physics Body 2D and Collider Set 2D with box shapes to Target and the four arena walls.
9. Press **Play**. Move with WASD or arrow keys.

The initial Scene uses colored rectangles and requires no external art assets.

## Gameplay scripts

- `assets/scripts/player.lua` — normalized movement using named Input Actions and delta time.
- `assets/scripts/target.lua` — safe AABB overlap query and Entity ID lookup.
- `assets/scripts/start_button.lua` — optional same-Entity UI Button callback and AudioSource example.

## Controls

| Action | Keys |
|---|---|
| Move up | W / Up |
| Move down | S / Down |
| Move left | A / Left |
| Move right | D / Right |
| Interact | Space |

## API concepts

- Entity position and physics query coordinates use Engine world units (pixels).
- `entity.get_position()` returns world position; `entity.get_local_position()` returns local position.
- Rotation is local radians; scale is local and dimensionless.
- `physics.overlap_aabb` returns a dense one-based Lua array of Entity IDs.
- `scene.find_entity(id)` returns an ID-backed safe Entity facade or nil.
- `audio.play/stop/is_playing` operate only on an AudioSource already assigned to the owning Entity.
- A validated Button click invokes `OnUIButtonClicked()` on scripts attached to that same Entity.

## Suggested exercises

1. Change Player movement speed.
2. Change the Target query bounds and inspect Script Diagnostics.
3. Add a second target and observe its Entity ID in the overlap results.
4. Add a UI Button, AudioSource and imported sound.
5. Introduce a Lua syntax error, inspect diagnostics, then fix it.

## Troubleshooting

- **No movement:** verify the Player Script component points to `player.lua`, is enabled, and the project Input Actions retain their defaults.
- **No physics results:** verify Physics Body 2D and Collider Set 2D are enabled and the Scene is in Play Mode.
- **No sound:** import an audio asset, assign it to the Button Entity's AudioSource, and confirm an output device is available.
- **Button callback does not fire:** verify the Button is interactable and the Script is attached to the same Entity.
- **Script error:** open Script Diagnostics / Console and check the file and line.

## Validation boundary

Automated checks validate project and Scene JSON, asset metadata, script entry points and documented API names. Manual Editor Play Mode, physics behavior, UI pointer interaction, sound output and standalone export are tracked separately in Task 3 Slice 5.
