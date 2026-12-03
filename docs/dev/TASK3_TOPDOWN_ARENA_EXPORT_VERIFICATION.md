# Task 3 — Top-down Arena Export and Runtime Verification

This checklist is the manual acceptance record for Task 3 Slice 5. It verifies the exported game runtime, not the Editor distribution. Keep the source project unchanged and export to a new empty folder outside the project.

## Before exporting

1. Build or obtain the same-version Windows EMBER Editor and ember_runtime.exe.
2. Open examples/topdown-arena/project.emberproject.
3. Complete the setup in the sample README:
   - Assign player.lua to Player and target.lua to Target.
   - Add the documented Physics Body 2D and Collider Set 2D components to Player, Target and the four arena walls.
   - Add an AudioSource and imported sound to the optional button Entity if testing audio.
   - Add a Canvas and interactable Button to that Entity if testing the UI callback.
4. Save the Scene and project. Confirm Script Diagnostics has no load or syntax errors.

## Editor Play Mode acceptance

- [ ] Project opens with no asset-registry errors.
- [ ] Player moves with WASD and arrow keys; diagonal movement is not faster.
- [ ] Player remains constrained by the arena walls.
- [ ] Target script reports nearby Entities through physics.overlap_aabb and scene.find_entity.
- [ ] Optional UI Button invokes OnUIButtonClicked() on its own Entity.
- [ ] Optional AudioSource plays/stops the assigned imported sound.
- [ ] Stop Play Mode; confirm the authoring Scene remains intact.
- [ ] Save the Scene after all intended components and Script assignments are present.

## Export

1. Choose File → Export Windows Game...
2. Select the Top-down Arena project and export to a new empty folder outside the source project.
3. Confirm export succeeds and the destination contains:
   - ember_runtime.exe
   - SDL3.dll and SDL3_image.dll (or the exact runtime DLL set recorded in ember-export.json)
   - THIRD_PARTY_NOTICES.md
   - ember-export.json
   - project.emberproject
   - scenes/main.emberscene
   - assets/scripts/*.lua and matching *.lua.emberasset metadata
   - all other project assets and metadata
4. Open ember-export.json; confirm platform is windows-x64, the runtime and project names are correct, and startup_scene resolves to the copied Scene.
5. Compare the exported Lua files with the source project; they must be identical.

## Standalone runtime

- [ ] Close the Editor completely.
- [ ] Copy the export folder to a different local directory (preferably a second Windows machine).
- [ ] Launch ember_runtime.exe from that folder without passing a project argument; it should discover the single .emberproject beside itself.
- [ ] Confirm the arena opens and renders.
- [ ] Confirm movement and collision behavior work.
- [ ] Confirm runtime log output has no missing script or asset errors.
- [ ] If optional UI/audio were configured, verify the click callback and sound on the target machine.
- [ ] Close and relaunch once to confirm the package does not depend on Editor state or source-tree files.

## Failure report

Record the Windows version, EMBER commit/build, exact checklist step, expected result, observed result, and attach ember-export.json plus the runtime log or screenshot. Do not report a standalone export as verified solely because the export folder was created.

## Automated coverage boundary

CI additionally runs ember_topdown_arena_export_tests. It uses a fixture runtime executable to exercise the real ProjectExporter against the checked-in sample and verifies that the project, startup Scene, all three Lua sources, their metadata, runtime dependency names, notices and manifest are staged correctly. It does not launch the graphical runtime, simulate input, or prove audio-device behavior; those remain manual checks above.
