#include "Engine/Scene/SceneSerializer.hpp"
#include "Engine/Physics/PhysicsComponentRegistration.hpp"
#include "Engine/Scene/AnimationComponentRegistration.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <memory>
#include <cmath>

namespace
{
class SerializableTestComponent final : public ember::Component
{
public:
    int value = 17;
    std::unique_ptr<ember::Component> Clone() const override
    {
        return std::make_unique<SerializableTestComponent>(*this);
    }
};

class ReentrantSceneLoadComponent final : public ember::Component
{
public:
    ember::Scene* scene = nullptr;
    std::string snapshot;
    bool rejected = false;
    std::unique_ptr<ember::Component> Clone() const override
    {
        return std::make_unique<ReentrantSceneLoadComponent>(*this);
    }
    void OnCreate(ember::Entity&) override
    {
        std::string error;
        rejected = scene != nullptr &&
            !ember::SceneSerializer::LoadFromString(*scene, snapshot, &error);
    }
};

int g_failures = 0;

void Check(bool condition, const char* description)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << description << '\n';
        ++g_failures;
    }
    else
    {
        std::cout << "[PASS] " << description << '\n';
    }
}
}

int main()
{
    const auto root = std::filesystem::temp_directory_path() / "ember_scene_serializer_tests";
    std::error_code filesystemError;
    std::filesystem::remove_all(root, filesystemError);

    ember::ComponentRegistry registry;
    registry.Register<SerializableTestComponent>("test.serializable", "Serializable Test",
        [](const ember::Component& component) -> nlohmann::json {
            return nlohmann::json{{"amount", static_cast<const SerializableTestComponent&>(component).value}};
        },
        [](ember::Component& component, const nlohmann::json& data) {
            if (!data.is_object() || !data.contains("amount") || !data.at("amount").is_number_integer()) return false;
            const int value = data.at("amount").get<int>();
            if (value < 0 || value > 1000) return false;
            static_cast<SerializableTestComponent&>(component).value = value;
            return true;
        }, 2);
    Check(registry.RegisterMigration("test.serializable", 1,
        [](nlohmann::json& data) {
            if (!data.is_object() || !data.contains("value") ||
                !data.at("value").is_number_integer()) return false;
            data["amount"] = data["value"];
            data.erase("value");
            return true;
        }), "Legacy generic component migration is registered");

    Check(ember::RegisterPhysicsComponents(registry),
          "Physics component serializers are registered");

    Check(ember::RegisterAnimationComponents(registry),
          "Animation component serializer is registered");

    ember::Scene source("Forest Level");
    auto& player = source.CreateEntity("Player");
    player.GetTransform().position = {12.5F, -8.0F};
    player.GetTransform().scale = {2.0F, 1.5F};
    player.GetTransform().rotation = 0.75F;
    player.SetActive(false);
    player.GetMovementComponent().enabled = true;
    player.GetMovementComponent().speed = 375.0F;
    player.AddComponent<SerializableTestComponent>().value = 73;

    auto& visual = player.GetRenderComponent();
    visual.size = {48.0F, 32.0F};
    visual.red = 20;
    visual.green = 40;
    visual.blue = 60;
    visual.alpha = 200;
    visual.visible = true;
    visual.sortingOrder = 12;
    visual.flipX = true;
    visual.flipY = false;
    visual.pivot = {0.5F, 0.5F};
    visual.textureAssetId = "asset-player-texture";
    visual.texture = ember::TextureHandle{999};

    auto& second = source.CreateEntity("Decoration");
    Check(second.GetRenderComponent().pivot.x == 0.5F &&
        second.GetRenderComponent().pivot.y == 0.5F && !second.GetRenderComponent().legacyPivot,
        "New render components default to center physics pivot");
    second.GetTransform().position = {100.0F, 200.0F};
    auto& nestedDecoration = source.CreateEntity("Nested Decoration");
    nestedDecoration.GetTransform().position = {5.0F, 7.0F};
    Check(source.SetParent(nestedDecoration.GetId(), second.GetId(), false),
          "Serializer fixture supports parent-child relationships");

    auto& playerHinge = player.AddComponent<ember::RevoluteJoint2D>();
    playerHinge.connectedEntity = second.GetId();
    playerHinge.localAnchorA = {12.0F, 8.0F};
    playerHinge.enableLimit = true;
    playerHinge.lowerAngle = -0.25F;
    playerHinge.upperAngle = 0.75F;
    auto& decorationRope = second.AddComponent<ember::DistanceJoint2D>();
    decorationRope.connectedEntity = player.GetId();
    decorationRope.localAnchorB = {4.0F, 5.0F};
    decorationRope.length = 180.0F;

    auto& spriteAnimation = player.AddComponent<ember::SpriteAnimation2D>();
    spriteAnimation.frameWidth = 24;
    spriteAnimation.frameHeight = 32;
    spriteAnimation.columns = 6;
    spriteAnimation.frameCount = 10;
    spriteAnimation.framesPerSecond = 12.0F;
    spriteAnimation.loop = false;

    auto& compound = source.CreateEntity("Compound");
    compound.GetTransform().rotation = 0.100000001F;
    auto& colliderSet = compound.AddComponent<ember::ColliderSet2D>();
    auto& boxEntry = colliderSet.AddBoxCollider();
    boxEntry.offset = {3.0F, -4.0F};
    boxEntry.halfExtents = {0.8F, 1.2F};
    boxEntry.density = 2.0F;
    boxEntry.categoryBits = 0x0002;
    const auto boxColliderId = boxEntry.id;
    auto& circleEntry = colliderSet.AddCircleCollider();
    circleEntry.radius = 1.75F;
    circleEntry.isSensor = true;
    circleEntry.maskBits = 0x0004;
    const auto circleColliderId = circleEntry.id;

    const auto scenePath = root / "scenes" / "forest.emberscene";
    std::string error;
    const bool saved = ember::SceneSerializer::Save(source, scenePath, &error, &registry);
    Check(saved, "Scene is saved to a versioned JSON file");
    if (!saved)
    {
        std::cerr << "Scene save error: " << error << '\n';
        std::filesystem::remove_all(root, filesystemError);
        return 1;
    }
    nlohmann::json savedDocument;
    {
        std::ifstream savedInput(scenePath);
        savedDocument = nlohmann::json::parse(savedInput);
    }
    Check(savedDocument.at("entities").at(0).at("components").at(0)
              .at("version").get<std::uint32_t>() == 2,
          "Saved component payload includes its schema version");

    ember::Scene loaded("Old Scene");
    loaded.CreateEntity("Will Be Replaced");
    Check(ember::SceneSerializer::Load(loaded, scenePath, &error, &registry),
          "Saved scene can be loaded");
    Check(loaded.GetName() == "Forest Level", "Scene name survives round-trip");
    std::string inMemorySnapshot;
    Check(ember::SceneSerializer::SerializeToString(source, inMemorySnapshot, &error, &registry),
          "Scene can be serialized to an in-memory snapshot");
    ember::Scene restoredFromSnapshot("Snapshot Target");
    Check(ember::SceneSerializer::LoadFromString(
              restoredFromSnapshot, inMemorySnapshot, &error, &registry),
          "In-memory snapshot can restore a Scene");
    Check(restoredFromSnapshot.GetName() == "Forest Level" &&
          restoredFromSnapshot.GetEntityCount() == source.GetEntityCount(),
          "In-memory snapshot preserves Scene identity and Entity count");
    const auto snapshotTargetName = restoredFromSnapshot.GetName();
    Check(!ember::SceneSerializer::LoadFromString(
              restoredFromSnapshot, "{ invalid json", &error, &registry),
          "Invalid in-memory snapshots are rejected");
    Check(restoredFromSnapshot.GetName() == snapshotTargetName &&
          restoredFromSnapshot.GetEntityCount() == source.GetEntityCount(),
          "Failed in-memory restore leaves the destination Scene unchanged");
    Check(loaded.GetEntityCount() == 4, "All entities survive round-trip");
    ember::Scene runningScene("Running Scene");
    runningScene.CreateEntity("Keep Me");
    runningScene.Start();
    const auto runningSceneName = runningScene.GetName();
    Check(!ember::SceneSerializer::LoadFromString(
              runningScene, inMemorySnapshot, &error, &registry),
          "Loading into a running Scene is rejected");
    Check(runningScene.IsStarted() && runningScene.GetName() == runningSceneName &&
          runningScene.GetEntityCount() == 1,
          "Rejected running-Scene load leaves runtime state unchanged");
    runningScene.Stop();

    ember::Scene startingScene("Starting Scene");
    auto& startingEntity = startingScene.CreateEntity("Load Guard");
    auto& loadGuard = startingEntity.AddComponent<ReentrantSceneLoadComponent>();
    loadGuard.scene = &startingScene;
    loadGuard.snapshot = inMemorySnapshot;
    startingScene.Start();
    Check(loadGuard.rejected,
          "Loading while Scene::Start is executing is rejected");
    Check(startingScene.GetName() == "Starting Scene" &&
          startingScene.GetEntityCount() == 1,
          "Rejected starting-Scene load leaves the destination unchanged");
    startingScene.Stop();

    constexpr std::size_t maximumSceneBytes = 64U * 1024U * 1024U;
    const std::string oversizedSnapshot(maximumSceneBytes + 1U, ' ');
    Check(!ember::SceneSerializer::LoadFromString(
              loaded, oversizedSnapshot, &error, &registry),
          "In-memory Scene data larger than 64 MiB is rejected");
    const auto* loadedNested = loaded.FindEntity(nestedDecoration.GetId());
    Check(loadedNested != nullptr && loadedNested->GetParentId() == second.GetId(),
          "Parent-child relationships survive Scene serialization");
    const auto loadedNestedWorld = loaded.GetWorldTransform(nestedDecoration.GetId());
    Check(loadedNestedWorld && loadedNestedWorld->position.x == 105.0F &&
          loadedNestedWorld->position.y == 207.0F,
          "Serialized local transforms compose correctly after loading hierarchy links");
    const auto* loadedAnimationOwner = loaded.FindEntity(player.GetId());
    const auto* loadedAnimation = loadedAnimationOwner
        ? loadedAnimationOwner->GetComponent<ember::SpriteAnimation2D>() : nullptr;
    Check(loadedAnimation && loadedAnimation->frameWidth == 24 &&
        loadedAnimation->frameHeight == 32 && loadedAnimation->columns == 6 &&
        loadedAnimation->frameCount == 10 && loadedAnimation->framesPerSecond == 12.0F &&
        !loadedAnimation->loop,
        "SpriteAnimation2D authoring settings survive full Scene serialization");
    const auto* loadedHingeOwner = loaded.FindEntity(player.GetId());
    const auto* loadedRopeOwner = loaded.FindEntity(second.GetId());
    const auto* loadedHinge = loadedHingeOwner
        ? loadedHingeOwner->GetComponent<ember::RevoluteJoint2D>() : nullptr;
    const auto* loadedRope = loadedRopeOwner
        ? loadedRopeOwner->GetComponent<ember::DistanceJoint2D>() : nullptr;
    Check(loadedHinge && loadedHinge->connectedEntity == second.GetId() &&
        loadedHinge->localAnchorA.x == 12.0F && loadedHinge->enableLimit &&
        loadedHinge->lowerAngle == -0.25F && loadedHinge->upperAngle == 0.75F,
        "RevoluteJoint2D reference and configuration survive full Scene serialization");
    Check(loadedRope && loadedRope->connectedEntity == player.GetId() &&
        loadedRope->localAnchorB.y == 5.0F && loadedRope->length == 180.0F,
        "DistanceJoint2D reference and configuration survive full Scene serialization");
    const auto* loadedCompound = loaded.FindEntity(compound.GetId());
    Check(loadedCompound != nullptr &&
          loadedCompound->GetTransform().rotation == compound.GetTransform().rotation,
          "Floating-point transforms survive shortest round-trip JSON serialization exactly");
    const auto* loadedSet = loadedCompound ? loadedCompound->GetComponent<ember::ColliderSet2D>() : nullptr;
    Check(loadedSet && loadedSet->colliders.size() == 2 &&
        loadedSet->colliders[0].id == boxColliderId &&
        loadedSet->colliders[1].id == circleColliderId &&
        loadedSet->colliders[0].offset.x == 3.0F &&
        loadedSet->colliders[0].density == 2.0F &&
        loadedSet->colliders[0].categoryBits == 0x0002 &&
        loadedSet->colliders[1].radius == 1.75F &&
        loadedSet->colliders[1].isSensor && loadedSet->colliders[1].maskBits == 0x0004,
        "ColliderSet2D survives full Scene serialization with stable IDs and settings");

    const auto* loadedPlayer = loaded.FindEntity(player.GetId());
    Check(loadedPlayer != nullptr, "Entity IDs are preserved");
    if (loadedPlayer != nullptr)
    {
        const auto& transform = loadedPlayer->GetTransform();
        const auto& loadedVisual = loadedPlayer->GetRenderComponent();
        Check(loadedPlayer->GetName() == "Player" && !loadedPlayer->IsActive(),
              "Entity name and active state survive round-trip");
        Check(transform.position.x == 12.5F && transform.position.y == -8.0F &&
              transform.scale.x == 2.0F && transform.scale.y == 1.5F &&
              transform.rotation == 0.75F,
              "Transform values survive round-trip");
        Check(loadedVisual.size.x == 48.0F && loadedVisual.size.y == 32.0F &&
              loadedVisual.red == 20 && loadedVisual.green == 40 &&
              loadedVisual.blue == 60 && loadedVisual.alpha == 200 &&
              loadedVisual.visible && loadedVisual.sortingOrder == 12 &&
              loadedVisual.flipX && !loadedVisual.flipY &&
              loadedVisual.pivot.x == 0.5F && loadedVisual.pivot.y == 0.5F &&
              !loadedVisual.legacyPivot,
              "Render values, sorting, flips and center pivot survive round-trip");
        const auto* generic = loadedPlayer->GetComponent<SerializableTestComponent>();
        Check(generic != nullptr && generic->value == 73,
              "Registered generic component data survives scene round-trip");
        Check(loadedPlayer->GetMovementComponent().enabled &&
              loadedPlayer->GetMovementComponent().speed == 375.0F,
              "Movement component settings survive round-trip");
        Check(loadedVisual.textureAssetId == "asset-player-texture",
              "Stable texture asset ID survives round-trip");
        Check(!loadedVisual.texture,
              "Runtime texture handles are not restored from serialized data");
    }

    const auto legacyPath = root / "legacy_component.emberscene";
    auto legacyDocument = savedDocument;
    auto& legacyRender = legacyDocument["entities"][0]["render"];
    legacyRender.erase("pivot");
    legacyRender.erase("legacy_pivot");
    legacyRender.erase("sorting_order");
    legacyRender.erase("flip_x");
    legacyRender.erase("flip_y");
    auto& legacyPayload = legacyDocument["entities"][0]["components"][0];
    legacyPayload.erase("version"); // Files from the previous format had no component version.
    legacyPayload["data"]["value"] = legacyPayload["data"]["amount"];
    legacyPayload["data"].erase("amount");
    {
        std::ofstream legacyOutput(legacyPath);
        legacyOutput << legacyDocument.dump(4);
    }
    ember::Scene legacyLoaded("Legacy Scene");
    Check(ember::SceneSerializer::Load(legacyLoaded, legacyPath, &error, &registry),
          "Versionless legacy component payloads load through the v1 migration");
    const auto* legacyPlayer = legacyLoaded.FindEntity(player.GetId());
    const auto* legacyComponent = legacyPlayer
        ? legacyPlayer->GetComponent<SerializableTestComponent>() : nullptr;
    Check(legacyComponent != nullptr && legacyComponent->value == 73,
          "Legacy component values survive schema migration");
    const auto* legacyVisual = legacyPlayer ? &legacyPlayer->GetRenderComponent() : nullptr;
    Check(legacyVisual != nullptr && legacyVisual->legacyPivot &&
        legacyVisual->pivot.x == 0.0F && legacyVisual->pivot.y == 0.0F &&
        legacyVisual->sortingOrder == 0 && !legacyVisual->flipX && !legacyVisual->flipY,
        "Legacy render data defaults to top-left physics origin and neutral sort/flip values");

    const auto legacyColliderPath = root / "legacy_box_collider.emberscene";
    ember::Scene legacySource("Legacy Box");
    auto& legacyEntity = legacySource.CreateEntity("Old Box");
    auto& legacyBox = legacyEntity.AddComponent<ember::BoxCollider2D>();
    legacyBox.halfExtents = {2.0F, 3.0F};
    legacyBox.offset = {0.25F, -0.5F};
    legacyBox.rotation = 0.4F;
    legacyBox.density = 2.5F;
    legacyBox.friction = 0.6F;
    legacyBox.restitution = 0.2F;
    legacyBox.isSensor = true;
    Check(ember::SceneSerializer::Save(legacySource, legacyColliderPath, &error, &registry),
        "Legacy collider fixture is written");
    ember::Scene migratedScene("Before Migration");
    Check(ember::SceneSerializer::Load(migratedScene, legacyColliderPath, &error, &registry),
        "Legacy BoxCollider2D scene loads");
    const auto* migratedEntity = migratedScene.FindEntity(legacyEntity.GetId());
    const auto* migratedSet = migratedEntity ? migratedEntity->GetComponent<ember::ColliderSet2D>() : nullptr;
    Check(migratedSet && migratedSet->colliders.size() == 1 &&
        migratedSet->colliders[0].shape == ember::ColliderShape2D::Box &&
        migratedSet->colliders[0].halfExtents.x == 2.0F &&
        migratedSet->colliders[0].halfExtents.y == 3.0F &&
        migratedSet->colliders[0].offset.x == 0.25F &&
        migratedSet->colliders[0].rotation == 0.4F &&
        migratedSet->colliders[0].density == 2.5F &&
        migratedSet->colliders[0].friction == 0.6F &&
        migratedSet->colliders[0].restitution == 0.2F &&
        migratedSet->colliders[0].isSensor &&
        !migratedEntity->HasComponent<ember::BoxCollider2D>(),
        "Legacy BoxCollider2D migrates to ColliderSet2D without losing settings");
    const auto migratedSavePath = root / "migrated_box.emberscene";
    Check(ember::SceneSerializer::Save(migratedScene, migratedSavePath, &error, &registry),
        "Migrated Scene saves");
    nlohmann::json migratedJson;
    { std::ifstream migratedInput(migratedSavePath); migratedJson = nlohmann::json::parse(migratedInput); }
    Check(migratedJson["entities"][0]["components"][0]["type"] == "ember.collider_set_2d",
        "Saving migrated Scene writes canonical ColliderSet2D data");

    const auto futureComponentPath = root / "future_component.emberscene";
    auto futureDocument = savedDocument;
    futureDocument["entities"][0]["components"][0]["version"] = 999;
    {
        std::ofstream futureOutput(futureComponentPath);
        futureOutput << futureDocument.dump(4);
    }
    const auto sceneBeforeFutureLoad = loaded.GetName();
    Check(!ember::SceneSerializer::Load(loaded, futureComponentPath, &error, &registry),
          "Future component schema versions are rejected by scene loading");
    Check(loaded.GetName() == sceneBeforeFutureLoad,
          "Failed future-component load leaves the destination scene unchanged");

    const auto nextEntityId = loaded.CreateEntity("Next").GetId();
    Check(nextEntityId > second.GetId(), "New entity IDs continue after deserialization");

    const auto oldName = loaded.GetName();
    const auto oldCount = loaded.GetEntityCount();
    const std::string duplicateEntity =
        R"({"id":1,"name":"Duplicate","active":true,"transform":{"position":[0,0],"scale":[1,1],"rotation":0},"render":{"size":[16,16],"tint":[255,255,255,255],"visible":true,"texture_asset_id":""}})";
    const auto duplicatePath = root / "duplicate.emberscene";
    {
        std::ofstream duplicate(duplicatePath);
        duplicate << R"({"schema_version":1,"scene_name":"Duplicate IDs","entities":[)"
                  << duplicateEntity << "," << duplicateEntity << R"(]})";
    }
    Check(!ember::SceneSerializer::Load(loaded, duplicatePath, &error),
          "Duplicate entity IDs are rejected");
    Check(loaded.GetName() == oldName && loaded.GetEntityCount() == oldCount,
          "Failed duplicate-ID load leaves the destination scene unchanged");

    const auto invalidParentPath = root / "invalid_parent.emberscene";
    auto invalidParentDocument = savedDocument;
    invalidParentDocument["entities"][0]["parent_id"] = 999999;
    { std::ofstream invalidParent(invalidParentPath); invalidParent << invalidParentDocument.dump(4); }
    Check(!ember::SceneSerializer::Load(loaded, invalidParentPath, &error, &registry),
          "Scene loading rejects missing parent references");

    const auto cyclePath = root / "hierarchy_cycle.emberscene";
    auto cycleDocument = savedDocument;
    cycleDocument["entities"][0]["parent_id"] = second.GetId();
    cycleDocument["entities"][1]["parent_id"] = player.GetId();
    { std::ofstream cycle(cyclePath); cycle << cycleDocument.dump(4); }
    Check(!ember::SceneSerializer::Load(loaded, cyclePath, &error, &registry),
          "Scene loading rejects cyclic parent-child references");

    const auto unsupportedPath = root / "unsupported.emberscene";
    {
        std::ofstream unsupported(unsupportedPath);
        unsupported << R"({"schema_version":999,"scene_name":"Future","entities":[]})";
    }
    Check(!ember::SceneSerializer::Load(loaded, unsupportedPath, &error),
          "Unsupported scene schema versions are rejected");

    const auto negativeSizePath = root / "negative_size.emberscene";
    {
        std::ofstream negativeSize(negativeSizePath);
        negativeSize << R"({"schema_version":1,"scene_name":"Negative Size","entities":[{"id":1,"name":"Bad Size","active":true,"transform":{"position":[0,0],"scale":[1,1],"rotation":0},"render":{"size":[-1,16],"tint":[255,255,255,255],"visible":true,"texture_asset_id":""}}]})";
    }
    Check(!ember::SceneSerializer::Load(loaded, negativeSizePath, &error),
          "Negative render dimensions are rejected");

    std::filesystem::remove_all(root, filesystemError);

    if (g_failures != 0)
    {
        std::cerr << g_failures << " scene serializer test(s) failed.\n";
        return 1;
    }

    std::cout << "All scene serializer tests passed.\n";
    return 0;
}
