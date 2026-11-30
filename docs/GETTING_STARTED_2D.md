# Your First 2D Project

> **Engine version:** 0.1.0  
> **Audience:** Beginner  
> **Estimated time:** 5–10 minutes

## Goal

Create a 2D project, open its startup Scene, move a Player in Play Mode, and return to the Editor without changing the saved authoring Scene.

## Prerequisites

- A Windows build of the EMBER Editor and its matching runtime files.
- Enough disk space to create a new project folder.
- No external scripting runtime is required for this walkthrough.

## Create a project

1. Launch **EMBER Editor**.
2. Choose **File → New Project...**.
3. Enter a project name, such as MyFirst2DGame.
4. Choose a new destination folder that does not already exist. EMBER does not overwrite an existing project directory.
5. Select the **2D Starter** template.
6. Click **Create Project**.

The Editor creates a .emberproject file, an assets/ folder, a scenes/main.emberscene startup Scene and a README.txt. The Starter Scene contains one visible Entity named **Player** with built-in movement enabled. The project also starts with named movement actions and keyboard bindings.

### Choose Blank 2D instead

Choose **Blank 2D** when you want an empty startup Scene. It still creates the project configuration, assets folder, startup Scene and default movement Input Actions, but it does not add a Player Entity. You can create an Entity from **Entity → Create Empty Entity**, select it, and enable **Movement → Enable keyboard movement** in the Inspector.

## Explore the Editor

- **Scene Hierarchy** lists the Entities in the open Scene. Select **Player**.
- **Inspector** shows the selected Entity's Transform, rendering and Movement settings. The Starter Player is positioned at (320, 240), rendered as a 48 × 48 colored rectangle, and has movement enabled.
- **2D Viewport** displays the Scene. The Player should be visible near the center.
- **Asset Browser** shows files under the project's assets/ directory. Imported resources belong in this folder so the project can resolve them consistently.
- **Console** provides Log and Script Diagnostics tabs.

## Run the project

1. Save the Scene with **Ctrl+S**.
2. Press **F5** or choose **Scene → Play**.
3. Select **Player** in Scene Hierarchy if it is not already selected.
4. Use **W/A/S/D** or the **Arrow keys** to move Player.
5. Press **Shift+F5** or choose **Scene → Stop**.

The Starter Player moves at 240 world units per second by default. Diagonal movement is normalized. Play Mode uses an isolated Scene clone, so runtime movement is discarded when you stop; the authoring Scene returns to its saved position.

## Customize movement

Select Player and change its Movement speed in the Inspector. You can disable the built-in keyboard movement toggle if you want to implement movement using your own Component or Script.

Project Input Settings provide named actions and physical keyboard bindings. The built-in templates configure MoveLeft, MoveRight, MoveUp and MoveDown with both WASD and arrow-key bindings. These bindings are stored in the .emberproject file.

## Troubleshooting

| Symptom | Likely cause | Resolution |
|---|---|---|
| Create Project fails | The destination already exists or cannot be written | Choose a new destination folder and check folder permissions |
| Player is not visible | The wrong Scene is open, or the Entity is inactive/hidden | Open the configured startup Scene and inspect Player's active and Visible settings |
| Player does not move | Play Mode is not running, Player is not selected, or Movement is disabled | Press F5, select Player in Scene Hierarchy, and enable its Movement setting |
| Play Mode will not start | The Editor is still handling a pending project/Scene operation | Resolve the status or Console error, save the Scene, then try again |
| Changes disappear after Stop | This is expected Play Mode behavior | Make changes in the authoring Scene after stopping, then save with Ctrl+S |

## Next steps

- Read [Play Mode](PLAY_MODE.md) for the runtime lifecycle, Input Actions and Lua integration.
- Read [Project Configuration](PROJECT_CONFIGURATION.md) to understand the .emberproject file.
- Read [Scripting](SCRIPTING_DESIGN.md) for the C++-first language policy and optional Lua backend.
- Read [Asset Import](ASSET_IMPORT.md) to bring textures and other supported resources into a project.
- Read [Editor Workspace](EDITOR_WORKSPACE.md) to learn the dockable panels, themes and Console.

## Version notes

This guide describes EMBER Engine 0.1.0 and the built-in Blank 2D / 2D Starter project templates. Template contents and runtime controls may change in later Engine versions.
