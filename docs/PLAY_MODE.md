# Play Mode

Play Mode runs an isolated clone of the authoring Scene. Changes made while playing are discarded when Stop is pressed; the authoring Scene remains unchanged.

## Starting and stopping

1. Save the Scene before testing (**File → Save Scene** or **Ctrl+S**).
2. Press **F5** or choose **Scene → Play**.
3. Press **Shift+F5** or choose **Scene → Stop** to return to editing.

The Editor disables authoring operations that would conflict with Play Mode. Stop before changing Components, editing Script source, or exporting a game.

## Built-in 2D movement

The **2D Starter** project includes a visible **Player** Entity with its Movement component enabled. Select Player in Scene Hierarchy to control it:

- **W**, **A**, **S**, **D** move up, left, down and right.
- **Arrow keys** provide the same directions.
- The default movement speed is **240 world units per second**.
- Diagonal movement is normalized, and movement is frame-rate independent.

The **Blank 2D** template starts with an empty Scene. Create an Entity, select it, and enable **Movement → Enable keyboard movement** in the Inspector to use the same built-in movement behavior.

Movement settings are stored in Scene data and survive save/load and Play Mode cloning. Older Scene files without movement settings load with movement disabled.

## Input Actions and Lua scripts

Project templates create named movement actions (MoveLeft, MoveRight, MoveUp, MoveDown) and bind each action to both WASD and the corresponding arrow key. The Input Settings workflow lets a project configure named actions and their physical keyboard bindings; settings are saved in the .emberproject file.

The Scene passes the current InputActionState to runtime Components and Script backends. A Lua Script can query named actions:

~~~lua
function OnUpdate(deltaSeconds)
    if input.is_down("MoveRight") then
        local x, y = entity:get_position()
        entity:set_position(x + 100 * deltaSeconds, y)
    end

    if input.was_pressed("Jump") then
        -- Respond once on the frame the action becomes pressed.
    end
end
~~~

The Lua backend supports OnCreate(), OnUpdate(deltaSeconds) and OnDestroy(). A Script asset must be tagged as Lua and assigned to a Script Component. Each active, enabled Script instance receives delta time and named input action state. Runtime failures are reported as Script Diagnostics and fault only the affected instance.

Lua is an optional embedded gameplay scripting backend. C++20 remains EMBER's primary Engine and native game-code language. The current built-in movement toggle is a separate starter workflow; it is not a general-purpose replacement for custom gameplay Components or Scripts.

## What Play Mode does not promise

Play Mode currently provides the Scene lifecycle, built-in 2D movement, registered Components, physics/audio systems and the available Script runtime integration. It is not yet a complete Godot-equivalent runtime: advanced animation authoring, a full gameplay debugger, breakpoints/hot reload and broader gameplay APIs remain separate roadmap work.
