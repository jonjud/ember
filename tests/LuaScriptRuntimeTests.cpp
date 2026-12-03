#include "Engine/Resources/AssetMetadataStore.hpp"
#include "Engine/Resources/AssetRegistry.hpp"
#include "Engine/Platform/InputMap.hpp"
#include "Engine/Scene/Scene.hpp"
#include "Engine/Scene/AudioComponents2D.hpp"
#include "Engine/UI/UIComponents2D.hpp"
#include "Engine/Physics/PhysicsComponents2D.hpp"
#include "Engine/Scripting/LuaScriptRuntime.hpp"
#include "Engine/Scripting/ScriptComponent.hpp"

#include <cmath>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace
{
int failures = 0;
void Check(bool condition, const char* message)
{
    if (!condition) { std::cerr << "[FAIL] " << message << '\n'; ++failures; }
    else std::cout << "[PASS] " << message << '\n';
}
}

int main()
{
    std::string validationError;
    std::size_t validationLine = 0;
    std::size_t validationColumn = 0;
    Check(ember::LuaScriptRuntime::ValidateSource(
        "function OnUpdate(dt)\n  local value = 42\nend\n", "valid.lua",
        &validationError, &validationLine, &validationColumn),
        "Lua source validator accepts valid syntax");
    Check(!ember::LuaScriptRuntime::ValidateSource(
        "function OnUpdate(dt)\n  local = 42\nend\n", "invalid.lua",
        &validationError, &validationLine, &validationColumn) &&
        validationLine == 2 && validationColumn > 0,
        "Lua source validator reports syntax error line and column");
    Check(!ember::LuaScriptRuntime::ValidateSource(
        "function OnUpdate()\n  local value = 1\n", "incomplete.lua",
        &validationError, &validationLine, &validationColumn) &&
        validationLine >= 2 && validationColumn > 0,
        "Lua source validator reports a useful location for near <eof> errors");

    const auto root = std::filesystem::temp_directory_path() / "ember_lua_script_runtime_tests";
    std::error_code filesystemError;
    std::filesystem::remove_all(root, filesystemError);
    std::filesystem::create_directories(root / "scripts", filesystemError);

    {
        std::ofstream script(root / "scripts" / "move.lua");
        script << R"lua(
local expectedElapsedSeconds = 0

function OnCreate()
    entity:set_position(10, 20)
    assert(string.dump == nil, "string.dump must be unavailable")
    local ok = pcall(setmetatable, {}, { __gc = function() end })
    assert(not ok, "script metatables must not install __gc finalizers")
    local textChunk = load("return 42", "text-only", "b")
    assert(textChunk ~= nil and textChunk() == 42, "load must force text mode")
    local binaryChunk = load("\27Lua")
    assert(binaryChunk == nil, "load must reject binary chunks")
end

function OnUpdate(deltaSeconds)
    expectedElapsedSeconds = expectedElapsedSeconds + deltaSeconds
    assert(math.abs(time.delta_seconds - deltaSeconds) < 0.0001,
        "time.delta_seconds matches the current callback")
    assert(math.abs(time.elapsed_seconds - expectedElapsedSeconds) < 0.0001,
        "time.elapsed_seconds accumulates active Scene time")
    local x, y = entity:get_position()
    entity:set_position(x + deltaSeconds * 100, y)
    if input.was_pressed("Jump") then
        entity:set_rotation(1.5)
    end
end

function OnDestroy()
    entity:set_position(99, 88)
end
)lua";
    }
    {
        std::ofstream script(root / "scripts" / "dot.lua");
        script << R"lua(
function OnCreate()
    local x, y = entity.get_position()
    assert(math.abs(x - 110) < 0.001 and math.abs(y - 70) < 0.001,
        "get_position must return world coordinates")
    entity.set_position(130, 90)
    local localX, localY = entity.get_local_position()
    assert(math.abs(localX - 30) < 0.001 and math.abs(localY - 40) < 0.001,
        "set_position must write world coordinates")
    assert(time.delta_seconds == 0 and time.elapsed_seconds == 0,
        "time context is initialized for OnCreate")
    local parent = entity.get_parent()
    assert(parent ~= nil and parent.get_name() == "Parent",
        "Entity facade can read its parent")
    assert(parent.get_child_count() == 1, "Entity facade can count children")
    local child = parent.get_child(1)
    assert(child ~= nil and child.id == entity.id,
        "Entity facade can read a child by one-based index")
    assert(scene.find_entity(entity.id).id == entity.id,
        "Scene lookup returns a validated Entity facade")
    assert(scene.find_entity(999999) == nil,
        "Scene lookup returns nil for a missing Entity")
    assert(string.find == nil and string.match == nil and
        string.gmatch == nil and string.gsub == nil,
        "unbounded Lua pattern functions must be unavailable")
    local ok = pcall(function() return string.rep("x", 1048577) end)
    assert(not ok, "string.rep must reject results larger than 1 MiB")
    log.info("dot-style api ready")
    log.warn("script warning test")
    log.error("script error test")
    print("lua-print", 7)
end
)lua";
    }
    {
        std::ofstream script(root / "scripts" / "traceback.lua");
        script << "function OnCreate()\n"
                  "  local function inner() error('traceback sentinel') end\n"
                  "  inner()\n"
                  "end\n";
    }
    {
        std::ofstream script(root / "scripts" / "cache.lua", std::ios::binary);
        script << "function OnCreate() entity.set_local_position(11, 12) end\n";
    }
    {
        std::ofstream script(root / "scripts" / "physics.lua");
        script << R"lua(
function OnCreate()
    entity.set_rotation(0.75)
    entity.set_scale(2, 3)
    assert(math.abs(entity.get_rotation() - 0.75) < 0.0001,
        "rotation uses the local Transform value in radians")
    local sx, sy = entity.get_scale()
    assert(math.abs(sx - 2) < 0.0001 and math.abs(sy - 3) < 0.0001,
        "scale uses local dimensionless Transform values")
    local hit = physics.raycast_closest(0, 50, 1, 0, 200)
    assert(hit ~= nil and hit.entity_id == scene.find_entity(hit.entity_id).id,
        "raycast returns a stable Entity ID snapshot")
    assert(hit.point_x > 0 and hit.fraction > 0 and hit.fraction <= 1,
        "raycast reports hit position and normalized fraction")
    local overlaps = physics.overlap_aabb(0, 0, 200, 100)
    assert(#overlaps >= 2 and overlaps[1] < overlaps[2],
        "AABB overlap returns sorted unique Entity IDs")
    local noHit = physics.raycast_closest(0, 500, 1, 0, 10)
    assert(noHit == nil, "raycast returns nil when no body is hit")
    local ok = pcall(function() physics.raycast_closest(0, 0, 0, 0, 10) end)
    assert(not ok, "raycast rejects zero direction")
    ok = pcall(function() physics.overlap_aabb(10, 10, 0, 0) end)
    assert(not ok, "AABB overlap rejects inverted bounds")
end
)lua";
    }
    {
        std::ofstream script(root / "scripts" / "audio_ui.lua");
        script << R"lua(
function OnCreate()
    assert(audio.play() == false, "audio.play returns false when no runtime source is loaded")
    assert(audio.stop() == false, "audio.stop returns false when no runtime source is loaded")
    assert(audio.is_playing() == false, "audio.is_playing returns false when no runtime source is loaded")
end

function OnUIButtonClicked()
    local x, y = entity.get_local_position()
    entity.set_local_position(x + 7, y + 9)
end
)lua";
    }
    {
        std::ofstream script(root / "scripts" / "loop.lua");
        script << "function OnUpdate(deltaSeconds)\n"
                  "  local ok = pcall(function() while true do end end)\n"
                  "  if not ok then entity:set_position(777, 777) end\n"
                  "end\n";
    }
    {
        std::ofstream script(root / "scripts" / "xloop.lua");
        script << "function OnUpdate(deltaSeconds)\n"
                  "  local ok = xpcall(function() while true do end end, function(err) return err end)\n"
                  "  if not ok then entity:set_position(888, 888) end\n"
                  "end\n";
    }
    {
        std::ofstream script(root / "scripts" / "invalid.lua");
        script << "function OnUpdate(\n";
    }
    {
        std::ofstream script(root / "scripts" / "global_lookup.lua");
        script << "function OnCreate()\n"
                  "  setmetatable(_G, { __index = function(_, key)\n"
                  "    if key == 'OnUpdate' then return function() entity:set_position(999, 999) end end\n"
                  "  end })\n"
                  "end\n";
    }

    ember::AssetMetadata moveMetadata;
    moveMetadata.assetId = "script-move";
    moveMetadata.type = ember::AssetType::Script;
    moveMetadata.scriptLanguage = "lua";
    moveMetadata.source = "scripts/move.lua";
    Check(ember::AssetMetadataStore::Save(
        root / "scripts" / "move.lua.emberasset", moveMetadata), "Move script metadata saved");

    ember::AssetMetadata dotMetadata;
    dotMetadata.assetId = "script-dot";
    dotMetadata.type = ember::AssetType::Script;
    dotMetadata.scriptLanguage = "lua";
    dotMetadata.source = "scripts/dot.lua";
    Check(ember::AssetMetadataStore::Save(
        root / "scripts" / "dot.lua.emberasset", dotMetadata), "Dot-style script metadata saved");

    ember::AssetMetadata tracebackMetadata;
    tracebackMetadata.assetId = "script-traceback";
    tracebackMetadata.type = ember::AssetType::Script;
    tracebackMetadata.scriptLanguage = "lua";
    tracebackMetadata.source = "scripts/traceback.lua";
    Check(ember::AssetMetadataStore::Save(
        root / "scripts" / "traceback.lua.emberasset", tracebackMetadata),
        "Traceback script metadata saved");

    ember::AssetMetadata cacheMetadata;
    cacheMetadata.assetId = "script-cache";
    cacheMetadata.type = ember::AssetType::Script;
    cacheMetadata.scriptLanguage = "lua";
    cacheMetadata.source = "scripts/cache.lua";
    Check(ember::AssetMetadataStore::Save(
        root / "scripts" / "cache.lua.emberasset", cacheMetadata), "Cache script metadata saved");

    ember::AssetMetadata physicsMetadata;
    physicsMetadata.assetId = "script-physics";
    physicsMetadata.type = ember::AssetType::Script;
    physicsMetadata.scriptLanguage = "lua";
    physicsMetadata.source = "scripts/physics.lua";
    Check(ember::AssetMetadataStore::Save(
        root / "scripts" / "physics.lua.emberasset", physicsMetadata),
        "Physics query script metadata saved");

    ember::AssetMetadata audioUiMetadata;
    audioUiMetadata.assetId = "script-audio-ui";
    audioUiMetadata.type = ember::AssetType::Script;
    audioUiMetadata.scriptLanguage = "lua";
    audioUiMetadata.source = "scripts/audio_ui.lua";
    Check(ember::AssetMetadataStore::Save(
        root / "scripts" / "audio_ui.lua.emberasset", audioUiMetadata),
        "Audio/UI callback script metadata saved");

    ember::AssetMetadata loopMetadata;
    loopMetadata.assetId = "script-loop";
    loopMetadata.type = ember::AssetType::Script;
    loopMetadata.scriptLanguage = "lua";
    loopMetadata.source = "scripts/loop.lua";
    Check(ember::AssetMetadataStore::Save(
        root / "scripts" / "loop.lua.emberasset", loopMetadata), "Loop script metadata saved");

    ember::AssetMetadata xloopMetadata;
    xloopMetadata.assetId = "script-xloop";
    xloopMetadata.type = ember::AssetType::Script;
    xloopMetadata.scriptLanguage = "lua";
    xloopMetadata.source = "scripts/xloop.lua";
    Check(ember::AssetMetadataStore::Save(
        root / "scripts" / "xloop.lua.emberasset", xloopMetadata), "xpcall loop metadata saved");

    ember::AssetMetadata lookupMetadata;
    lookupMetadata.assetId = "script-global-lookup";
    lookupMetadata.type = ember::AssetType::Script;
    lookupMetadata.scriptLanguage = "lua";
    lookupMetadata.source = "scripts/global_lookup.lua";
    Check(ember::AssetMetadataStore::Save(
        root / "scripts" / "global_lookup.lua.emberasset", lookupMetadata),
        "Global lookup script metadata saved");

    ember::AssetMetadata invalidMetadata;
    invalidMetadata.assetId = "script-invalid";
    invalidMetadata.type = ember::AssetType::Script;
    invalidMetadata.scriptLanguage = "lua";
    invalidMetadata.source = "scripts/invalid.lua";
    Check(ember::AssetMetadataStore::Save(
        root / "scripts" / "invalid.lua.emberasset", invalidMetadata), "Invalid script metadata saved");

    ember::AssetMetadata pythonMetadata;
    pythonMetadata.assetId = "script-python";
    pythonMetadata.type = ember::AssetType::Script;
    pythonMetadata.source = "scripts/other.py";
    pythonMetadata.scriptLanguage = "python";
    Check(ember::AssetMetadataStore::Save(
        root / "scripts" / "other.py.emberasset", pythonMetadata), "Python metadata fixture saved");

    std::ofstream(root / "scripts" / "other.py") << "print('not lua')";

    ember::AssetRegistry assets(root);
    Check(assets.Scan(), "Script asset registry scans successfully");

    ember::Scene scene("Lua Runtime Tests");
    ember::Logger logger;
    scene.SetLogger(&logger);
    auto& parent = scene.CreateEntity("Parent");
    parent.GetTransform().position = {100.0F, 50.0F};
    auto& dotActor = scene.CreateEntity("Dot Actor");
    dotActor.GetTransform().position = {10.0F, 20.0F};
    Check(scene.SetParent(dotActor.GetId(), parent.GetId(), false), "Dot-style test Entity parent assigned");
    auto& dotScript = dotActor.AddComponent<ember::ScriptComponent>();
    dotScript.scriptAssetId = "script-dot";

    auto& tracebackActor = scene.CreateEntity("Traceback");
    auto& tracebackScript = tracebackActor.AddComponent<ember::ScriptComponent>();
    tracebackScript.scriptAssetId = "script-traceback";

    auto& actor = scene.CreateEntity("Actor");
    auto& script = actor.AddComponent<ember::ScriptComponent>();
    script.scriptAssetId = "script-move";

    auto& loopActor = scene.CreateEntity("Loop");
    auto& loopScript = loopActor.AddComponent<ember::ScriptComponent>();
    loopScript.scriptAssetId = "script-loop";

    auto& uiActor = scene.CreateEntity("UI Button");
    auto& uiAudio = uiActor.AddComponent<ember::AudioSource2D>();
    uiAudio.audioAssetId = "missing-audio-asset";
    auto& uiButton = uiActor.AddComponent<ember::UIButton2D>();
    auto& uiScript = uiActor.AddComponent<ember::ScriptComponent>();
    uiScript.scriptAssetId = "script-audio-ui";

    auto& xloopActor = scene.CreateEntity("XLoop");
    auto& xloopScript = xloopActor.AddComponent<ember::ScriptComponent>();
    xloopScript.scriptAssetId = "script-xloop";

    auto& lookupActor = scene.CreateEntity("Lookup");
    auto& lookupScript = lookupActor.AddComponent<ember::ScriptComponent>();
    lookupScript.scriptAssetId = "script-global-lookup";

    auto& pythonActor = scene.CreateEntity("Python");
    auto& pythonScript = pythonActor.AddComponent<ember::ScriptComponent>();
    pythonScript.scriptAssetId = "script-python";

    auto& invalidActor = scene.CreateEntity("Invalid");
    auto& invalidScript = invalidActor.AddComponent<ember::ScriptComponent>();
    invalidScript.scriptAssetId = "script-invalid";

    ember::Scene physicsScene("Lua Physics Query Tests");
    auto& queryActor = physicsScene.CreateEntity("Query Actor");
    auto& queryBody = queryActor.AddComponent<ember::PhysicsBody2D>();
    queryBody.type = ember::PhysicsBodyType2D::Static;
    auto& queryCollider = queryActor.AddComponent<ember::ColliderSet2D>();
    auto& queryShape = queryCollider.AddBoxCollider();
    queryShape.halfExtents = {5.0F, 5.0F};
    auto& target = physicsScene.CreateEntity("Target");
    target.GetTransform().position = {50.0F, 50.0F};
    auto& targetBody = target.AddComponent<ember::PhysicsBody2D>();
    targetBody.type = ember::PhysicsBodyType2D::Static;
    auto& targetCollider = target.AddComponent<ember::ColliderSet2D>();
    auto& targetShape = targetCollider.AddBoxCollider();
    targetShape.halfExtents = {10.0F, 10.0F};
    auto& queryScript = queryActor.AddComponent<ember::ScriptComponent>();
    queryScript.scriptAssetId = "script-physics";

    ember::LuaScriptRuntime runtime(assets);
    physicsScene.Start(nullptr, &assets, &runtime);
    Check(physicsScene.GetScriptInstanceCount() == 1,
        "Lua physics query fixture creates its script instance");
    Check(physicsScene.GetScriptDiagnostics().empty(),
        "Lua Transform parity and physics query APIs accept valid input");
    physicsScene.Stop();

    scene.Start(nullptr, &assets, &runtime);
    Check(scene.GetScriptInstanceCount() == 6,
        "Lua creates independent instances and rejects invalid source and mismatched languages");
    Check(std::abs(uiActor.GetTransform().position.x) < 0.001F &&
          std::abs(uiActor.GetTransform().position.y) < 0.001F,
        "Audio Lua controls safely report unavailable runtime audio sources");
    Check(scene.DispatchUIButtonClicked(uiActor.GetId()),
        "Validated UI Button dispatch reaches the owning Lua script callback");
    Check(std::abs(uiActor.GetTransform().position.x - 7.0F) < 0.001F &&
          std::abs(uiActor.GetTransform().position.y - 9.0F) < 0.001F,
        "OnUIButtonClicked can safely use the current Entity facade");
    uiButton.interactable = false;
    Check(!scene.DispatchUIButtonClicked(uiActor.GetId()) &&
          std::abs(uiActor.GetTransform().position.x - 7.0F) < 0.001F,
        "Disabled UI interaction does not dispatch Lua callbacks");
    Check(std::abs(dotActor.GetTransform().position.x - 30.0F) < 0.001F &&
          std::abs(dotActor.GetTransform().position.y - 40.0F) < 0.001F,
        "Dot-style entity APIs use world position while local access remains explicit");
    bool hasTraceback = false;
    for (const std::string& diagnostic : scene.GetScriptDiagnostics())
        if (diagnostic.find("traceback sentinel") != std::string::npos &&
            diagnostic.find("stack traceback") != std::string::npos)
            hasTraceback = true;
    Check(hasTraceback, "Lua lifecycle errors include a traceback");
    bool hasScriptInfo = false;
    bool hasScriptWarning = false;
    bool hasScriptError = false;
    bool hasPrint = false;
    for (const ember::LogEntry& entry : logger.Snapshot())
    {
        if (entry.category != "Script") continue;
        if (entry.level == ember::LogLevel::Info) hasScriptInfo = true;
        if (entry.level == ember::LogLevel::Warning) hasScriptWarning = true;
        if (entry.level == ember::LogLevel::Error) hasScriptError = true;
        if (entry.message == "lua-print\t7") hasPrint = true;
    }
    Check(hasScriptInfo && hasScriptWarning && hasScriptError && hasPrint,
        "Lua log API and print route messages through the Engine Logger");
    Check(lookupActor.GetTransform().position.x == 0.0F &&
          lookupActor.GetTransform().position.y == 0.0F,
        "Lifecycle callback lookup ignores globals synthesized by a _G metatable");
    Check(pythonActor.GetTransform().position.x == 0.0F,
        "Lua backend refuses assets tagged for a different scripting language");
    Check(actor.GetTransform().position.x == 10.0F &&
          actor.GetTransform().position.y == 20.0F,
        "OnCreate can read and modify its owning Entity Transform");

    ember::InputMap input;
    (void)input.BindAction("Jump", SDL_SCANCODE_SPACE);
    input.Update({SDL_SCANCODE_SPACE});
    scene.Update(0.5F, input.GetActionState());
    Check(actor.GetTransform().position.x == 60.0F &&
          actor.GetTransform().rotation == 1.5F,
        "OnUpdate receives delta time and named input action edges");
    Check(!scene.GetScriptDiagnostics().empty(),
        "Instruction budget violations escape nested pcall and stop the callback");
    Check(loopActor.GetTransform().position.x == 0.0F &&
          loopActor.GetTransform().position.y == 0.0F,
        "pcall cannot swallow an instruction-budget violation and continue execution");
    Check(xloopActor.GetTransform().position.x == 0.0F &&
          xloopActor.GetTransform().position.y == 0.0F,
        "xpcall cannot swallow an instruction-budget violation and continue execution");

    input.Update({});
    scene.Update(0.25F, input.GetActionState());
    Check(actor.GetTransform().position.x == 85.0F,
        "A faulted Lua instance is isolated while healthy scripts keep updating");

    scene.Stop();
    Check(actor.GetTransform().position.x == 99.0F &&
          actor.GetTransform().position.y == 88.0F,
        "OnDestroy runs before the owning Scene releases script instances");

    ember::Scene cacheScene("Lua Source Cache Tests");
    auto& cacheActorA = cacheScene.CreateEntity("Cache A");
    auto& cacheActorB = cacheScene.CreateEntity("Cache B");
    auto& cacheActorC = cacheScene.CreateEntity("Cache C");
    ember::ScriptComponent cacheComponent;
    cacheComponent.scriptAssetId = "script-cache";
    ember::LuaScriptRuntime cacheRuntime(assets);
    cacheRuntime.SetSceneContext(&cacheScene);
    Check(cacheRuntime.Initialize(), "Lua source-cache runtime initializes");
    const auto cachePath = root / "scripts" / "cache.lua";
    auto writeCacheScript = [&cachePath](int x, int y)
    {
        std::ofstream script(cachePath, std::ios::binary | std::ios::trunc);
        script << "function OnCreate() entity.set_local_position(" << x << ", " << y << ") end\n";
    };
    const auto requestedCacheTime = std::filesystem::file_time_type::clock::now() -
        std::chrono::hours(1);
    std::filesystem::last_write_time(cachePath, requestedCacheTime, filesystemError);
    const auto originalCacheTime = std::filesystem::last_write_time(cachePath, filesystemError);
    const auto originalCacheSize = std::filesystem::file_size(cachePath, filesystemError);
    const auto cacheHandleA = cacheRuntime.CreateInstance(cacheComponent, cacheActorA);
    writeCacheScript(21, 22);
    std::filesystem::last_write_time(cachePath, originalCacheTime, filesystemError);
    const auto restoredCacheTime = std::filesystem::last_write_time(cachePath, filesystemError);
    const auto restoredCacheSize = std::filesystem::file_size(cachePath, filesystemError);
    Check(!filesystemError && restoredCacheTime == originalCacheTime &&
          restoredCacheSize == originalCacheSize,
        "Cache fixture restores its original file metadata");
    const auto cacheHandleB = cacheRuntime.CreateInstance(cacheComponent, cacheActorB);
    Check(cacheHandleA.has_value() && cacheHandleB.has_value(),
        "Multiple Lua instances can be created from one cached Script asset");
    if (cacheHandleA && cacheHandleB)
    {
        const bool invokedA = cacheRuntime.InvokeOnCreate(*cacheHandleA, cacheActorA);
        const bool invokedB = cacheRuntime.InvokeOnCreate(*cacheHandleB, cacheActorB);
        Check(invokedA, "First cached Lua instance invokes OnCreate");
        Check(invokedB, "Second cached Lua instance invokes OnCreate");
        Check(cacheActorA.GetTransform().position.x == 11.0F &&
              cacheActorA.GetTransform().position.y == 12.0F &&
              cacheActorB.GetTransform().position.x == 11.0F &&
              cacheActorB.GetTransform().position.y == 12.0F,
            "Unchanged asset metadata reuses the cached source text across instances");
    }
    writeCacheScript(31, 32);
    const auto requestedChangedCacheTime = originalCacheTime + std::chrono::minutes(1);
    std::filesystem::last_write_time(cachePath, requestedChangedCacheTime, filesystemError);
    const auto changedCacheTime = std::filesystem::last_write_time(cachePath, filesystemError);
    Check(!filesystemError && changedCacheTime != originalCacheTime,
        "Cache fixture assigns a distinct modification time");
    const auto cacheHandleC = cacheRuntime.CreateInstance(cacheComponent, cacheActorC);
    Check(cacheHandleC.has_value(), "Lua source cache reloads after the asset timestamp changes");
    if (cacheHandleC)
        Check(cacheRuntime.InvokeOnCreate(*cacheHandleC, cacheActorC) &&
              cacheActorC.GetTransform().position.x == 31.0F &&
              cacheActorC.GetTransform().position.y == 32.0F,
            "Source cache invalidates when the asset modification time changes");
    cacheRuntime.Shutdown();

    std::filesystem::remove_all(root, filesystemError);
    if (failures != 0) return 1;
    std::cout << "All Lua ScriptRuntime tests passed.\n";
    return 0;
}
