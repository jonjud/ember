#include "Engine/Scene/Scene.hpp"
#include "Engine/Physics/PhysicsComponents2D.hpp"
#include "Engine/Resources/AssetRegistry.hpp"
#include "Engine/Scene/AudioComponents2D.hpp"
#include "Engine/UI/UIComponents2D.hpp"
#include "Engine/Scripting/ScriptComponent.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

namespace ember
{
namespace
{
Vector2 RotateVector(const Vector2& value, float radians)
{
    const float cosine = std::cos(radians);
    const float sine = std::sin(radians);
    return {value.x * cosine - value.y * sine, value.x * sine + value.y * cosine};
}

Transform2D CombineTransforms(const Transform2D& parent, const Transform2D& local)
{
    Transform2D world;
    world.position = parent.position + RotateVector(
        {local.position.x * parent.scale.x, local.position.y * parent.scale.y}, parent.rotation);
    world.scale = {parent.scale.x * local.scale.x, parent.scale.y * local.scale.y};
    world.rotation = parent.rotation + local.rotation;
    return world;
}

constexpr float kPhysicsFixedTimeStep = 1.0F / 60.0F;
constexpr float kPhysicsInterpolationPi = 3.14159265358979323846F;
constexpr std::size_t kMaximumHierarchyDepth = 256;
constexpr std::size_t kMaximumPhysicsDiagnostics = 128;

Vector2 GetRenderBodyOriginOffset(const Transform2D& transform, const RenderComponent2D& render)
{
    if (render.legacyPivot || (!render.visible && render.textureAssetId.empty())) return {};
    const Vector2 localOffset{
        render.size.x * transform.scale.x * render.pivot.x,
        render.size.y * transform.scale.y * render.pivot.y
    };
    return RotateVector(localOffset, transform.rotation);
}

Vector2 GetPhysicsOriginPosition(const Transform2D& transform, const RenderComponent2D& render)
{
    return transform.position + GetRenderBodyOriginOffset(transform, render);
}
} // namespace

Scene::Scene(std::string name) : m_name(std::move(name)) {}
Scene::~Scene() { Stop(); }

Scene::Scene(Scene&& other) noexcept { MoveFrom(std::move(other)); }

Scene& Scene::operator=(Scene&& other) noexcept
{
    if (this != &other)
    {
        Stop();
        m_entities.clear();
        MoveFrom(std::move(other));
    }
    return *this;
}

void Scene::MoveFrom(Scene&& other) noexcept
{
    m_name = std::move(other.m_name);
    m_logger = other.m_logger;
    m_loggedAudioDiagnostics = other.m_loggedAudioDiagnostics;
    m_loggedPhysicsDiagnostics = other.m_loggedPhysicsDiagnostics;
    m_loggedScriptDiagnostics = other.m_loggedScriptDiagnostics;
    m_loggedComponentDiagnostics = other.m_loggedComponentDiagnostics;
    m_nextEntityId = other.m_nextEntityId;
    m_entities = std::move(other.m_entities);
    m_started = other.m_started;
    m_starting = other.m_starting;
    m_updating = other.m_updating;
    m_stopping = other.m_stopping;
    m_stopRequested = other.m_stopRequested;
    m_clearRequested = other.m_clearRequested;
    m_physicsWorld = std::move(other.m_physicsWorld);
    m_audioEngine = other.m_audioEngine;
    m_audioSources = std::move(other.m_audioSources);
    m_scriptRuntime = other.m_scriptRuntime;
    m_scriptRuntimeInitialized = other.m_scriptRuntimeInitialized;
    if (m_scriptRuntime != nullptr)
    {
        m_scriptRuntime->SetSceneContext(this);
        m_scriptRuntime->SetLogger(m_logger);
    }
    m_scriptInstances = std::move(other.m_scriptInstances);
    m_scriptDiagnostics = std::move(other.m_scriptDiagnostics);
    m_componentDiagnostics = std::move(other.m_componentDiagnostics);
    m_audioDiagnostics = std::move(other.m_audioDiagnostics);
    m_physicsBodies = std::move(other.m_physicsBodies);
    m_physicsBodyEntityIds = std::move(other.m_physicsBodyEntityIds);
    m_physicsBodyConfigs = std::move(other.m_physicsBodyConfigs);
    m_physicsInterpolation = std::move(other.m_physicsInterpolation);
    m_physicsInterpolationEnabled = other.m_physicsInterpolationEnabled;
    m_physicsDiagnostics = std::move(other.m_physicsDiagnostics);
    m_physicsContactEvents = std::move(other.m_physicsContactEvents);
    m_activeContactCounts = std::move(other.m_activeContactCounts);
    m_physicsAccumulator = other.m_physicsAccumulator;
    m_elapsedSeconds = other.m_elapsedSeconds;
    other.m_audioEngine = nullptr;
    other.m_scriptRuntime = nullptr;
    other.m_scriptRuntimeInitialized = false;
    other.m_scriptInstances.clear();
    other.m_audioSources.clear();
    other.m_nextEntityId = 1;
    other.m_started = false;
    other.m_starting = false;
    other.m_updating = false;
    other.m_stopping = false;
    other.m_stopRequested = false;
    other.m_clearRequested = false;
    other.m_physicsAccumulator = 0.0F;
    other.m_elapsedSeconds = 0.0F;
}

void Scene::SetName(std::string name) { m_name = std::move(name); }

void Scene::SetLogger(Logger* logger) noexcept
{
    m_logger = logger;
    if (m_scriptRuntime != nullptr) m_scriptRuntime->SetLogger(logger);
    m_loggedAudioDiagnostics = 0;
    m_loggedPhysicsDiagnostics = 0;
    m_loggedScriptDiagnostics = 0;
    m_loggedComponentDiagnostics = 0;
    FlushDiagnosticsToLogger();
}

void Scene::FlushDiagnosticsToLogger() noexcept
{
    if (m_logger == nullptr) return;

    if (m_loggedAudioDiagnostics > m_audioDiagnostics.size()) m_loggedAudioDiagnostics = 0;
    if (m_loggedPhysicsDiagnostics > m_physicsDiagnostics.size()) m_loggedPhysicsDiagnostics = 0;
    if (m_loggedScriptDiagnostics > m_scriptDiagnostics.size()) m_loggedScriptDiagnostics = 0;
    if (m_loggedComponentDiagnostics > m_componentDiagnostics.size()) m_loggedComponentDiagnostics = 0;

    for (; m_loggedAudioDiagnostics < m_audioDiagnostics.size(); ++m_loggedAudioDiagnostics)
        m_logger->Warning("Audio", m_audioDiagnostics[m_loggedAudioDiagnostics]);
    for (; m_loggedPhysicsDiagnostics < m_physicsDiagnostics.size(); ++m_loggedPhysicsDiagnostics)
        m_logger->Error("Physics", m_physicsDiagnostics[m_loggedPhysicsDiagnostics]);
    for (; m_loggedScriptDiagnostics < m_scriptDiagnostics.size(); ++m_loggedScriptDiagnostics)
        m_logger->Error("Scripting", m_scriptDiagnostics[m_loggedScriptDiagnostics]);
    for (; m_loggedComponentDiagnostics < m_componentDiagnostics.size(); ++m_loggedComponentDiagnostics)
        m_logger->Error("Components", m_componentDiagnostics[m_loggedComponentDiagnostics]);
}

void Scene::AddPhysicsDiagnostic(std::string message) noexcept
{
    if (message.empty() || m_physicsDiagnostics.size() >= kMaximumPhysicsDiagnostics ||
        std::find(m_physicsDiagnostics.begin(), m_physicsDiagnostics.end(), message) !=
            m_physicsDiagnostics.end())
        return;
    try { m_physicsDiagnostics.push_back(std::move(message)); }
    catch (...) {}
}

void Scene::BuildPhysicsWorld() noexcept
{
    DestroyPhysicsWorld();
    m_physicsDiagnostics.clear();
    m_loggedPhysicsDiagnostics = 0;
    try
    {
        m_physicsWorld = std::make_unique<PhysicsWorld>();
    }
    catch (const std::exception& exception)
    {
        AddPhysicsDiagnostic(std::string("Could not create PhysicsWorld: ") + exception.what());
        return;
    }

    constexpr float pixelsToMeters = 0.01F;
    for (const auto& [entityId, entity] : m_entities)
    {
        auto* bodyConfig = entity->GetComponent<PhysicsBody2D>();
        const auto* colliderSet = entity->GetComponent<ColliderSet2D>();
        const auto* box = entity->GetComponent<BoxCollider2D>();
        const auto* circle = entity->GetComponent<CircleCollider2D>();
        const bool hasLegacyCollider = box != nullptr || circle != nullptr;
        if (bodyConfig == nullptr)
        {
            if (hasLegacyCollider || colliderSet != nullptr)
                AddPhysicsDiagnostic("Entity " + std::to_string(entityId) +
                    " has a collider but no PhysicsBody2D; physics was skipped.");
            continue;
        }
        if (!bodyConfig->enabled) continue;
        if ((box != nullptr && circle != nullptr) ||
            (colliderSet != nullptr && hasLegacyCollider))
        {
            AddPhysicsDiagnostic("Entity " + std::to_string(entityId) +
                " has conflicting legacy and ColliderSet2D collider components; physics was skipped.");
            continue;
        }
        if (colliderSet != nullptr && !colliderSet->HasValidColliderIds())
        {
            AddPhysicsDiagnostic("Entity " + std::to_string(entityId) +
                " has invalid or duplicate ColliderSet2D IDs; physics was skipped.");
            continue;
        }

        PhysicsBodyHandle handle{};
        try
        {
            const Transform2D transform = GetWorldTransform(entityId).value_or(entity->GetTransform());
            PhysicsBodyDefinition2D bodyDefinition;
            bodyDefinition.type = bodyConfig->type;
            const Vector2 physicsOrigin = GetPhysicsOriginPosition(transform, entity->GetRenderComponent());
            bodyDefinition.position = {physicsOrigin.x * pixelsToMeters,
                physicsOrigin.y * pixelsToMeters};
            bodyDefinition.rotation = transform.rotation;
            bodyDefinition.gravityScale = bodyConfig->gravityScale;
            bodyDefinition.linearDamping = bodyConfig->linearDamping;
            bodyDefinition.angularDamping = bodyConfig->angularDamping;
            handle = m_physicsWorld->CreateBody(bodyDefinition);
            if (!handle)
            {
                AddPhysicsDiagnostic("Entity " + std::to_string(entityId) +
                    " could not create its physics body.");
                continue;
            }

            const auto addCollider = [this, handle](const Collider2D& entry)
            {
                switch (entry.shape)
                {
                case ColliderShape2D::Box:
                {
                    PhysicsBoxColliderDefinition2D collider;
                    collider.halfExtents = {entry.halfExtents.x * pixelsToMeters,
                        entry.halfExtents.y * pixelsToMeters};
                    collider.offset = {entry.offset.x * pixelsToMeters,
                        entry.offset.y * pixelsToMeters};
                    collider.rotation = entry.rotation;
                    collider.density = entry.density;
                    collider.friction = entry.friction;
                    collider.restitution = entry.restitution;
                    collider.isSensor = entry.isSensor;
                    collider.categoryBits = entry.categoryBits;
                    collider.maskBits = entry.maskBits;
                    return m_physicsWorld->AddBoxCollider(handle, collider);
                }
                case ColliderShape2D::Circle:
                {
                    PhysicsCircleColliderDefinition2D collider;
                    collider.radius = entry.radius * pixelsToMeters;
                    collider.offset = {entry.offset.x * pixelsToMeters,
                        entry.offset.y * pixelsToMeters};
                    collider.density = entry.density;
                    collider.friction = entry.friction;
                    collider.restitution = entry.restitution;
                    collider.isSensor = entry.isSensor;
                    collider.categoryBits = entry.categoryBits;
                    collider.maskBits = entry.maskBits;
                    return m_physicsWorld->AddCircleCollider(handle, collider);
                }
                }
                return false;
            };

            bool colliderCreated = true;
            if (colliderSet != nullptr)
            {
                for (const Collider2D& entry : colliderSet->colliders)
                {
                    if (!addCollider(entry))
                    {
                        colliderCreated = false;
                        break;
                    }
                }
            }
            else if (box != nullptr)
            {
                Collider2D entry(ColliderShape2D::Box, 1);
                entry.halfExtents = box->halfExtents;
                entry.offset = box->offset;
                entry.rotation = box->rotation;
                entry.density = box->density;
                entry.friction = box->friction;
                entry.restitution = box->restitution;
                entry.isSensor = box->isSensor;
                colliderCreated = addCollider(entry);
            }
            else if (circle != nullptr)
            {
                Collider2D entry(ColliderShape2D::Circle, 1);
                entry.radius = circle->radius;
                entry.offset = circle->offset;
                entry.density = circle->density;
                entry.friction = circle->friction;
                entry.restitution = circle->restitution;
                entry.isSensor = circle->isSensor;
                colliderCreated = addCollider(entry);
            }

            if (!colliderCreated)
            {
                (void)m_physicsWorld->DestroyBody(handle);
                AddPhysicsDiagnostic("Entity " + std::to_string(entityId) +
                    " has invalid collider configuration; its physics body was discarded.");
                continue;
            }
            m_physicsBodies.emplace(entityId, handle);
            m_physicsBodyEntityIds.emplace(handle.value, entityId);
            m_physicsBodyConfigs.emplace(entityId, bodyConfig);
            if (bodyConfig->type == PhysicsBodyType2D::Dynamic)
            {
                const PhysicsTransform2D initialTransform{bodyDefinition.position, bodyDefinition.rotation};
                m_physicsInterpolation.emplace(entityId,
                    PhysicsInterpolationState{initialTransform, initialTransform});
            }
        }
        catch (const std::exception& exception)
        {
            m_physicsBodies.erase(entityId);
            m_physicsBodyEntityIds.erase(handle.value);
            m_physicsBodyConfigs.erase(entityId);
            m_physicsInterpolation.erase(entityId);
            if (handle) (void)m_physicsWorld->DestroyBody(handle);
            AddPhysicsDiagnostic("Entity " + std::to_string(entityId) +
                " physics setup failed: " + exception.what());
        }
    }

    // Resolve Entity references only after all runtime bodies have been created.
    for (const auto& [entityId, entity] : m_entities)
    {
        const auto ownerBody = m_physicsBodies.find(entityId);
        if (const auto* joint = entity->GetComponent<RevoluteJoint2D>())
        {
            const auto targetBody = m_physicsBodies.find(joint->connectedEntity);
            if (joint->connectedEntity == entityId || ownerBody == m_physicsBodies.end() ||
                targetBody == m_physicsBodies.end())
            {
                AddPhysicsDiagnostic("Entity " + std::to_string(entityId) +
                    " has a RevoluteJoint2D with a missing, self, disabled, or invalid body reference.");
            }
            else
            {
                PhysicsRevoluteJointDefinition2D definition;
                definition.bodyA = ownerBody->second;
                definition.bodyB = targetBody->second;
                definition.localAnchorA = {joint->localAnchorA.x * pixelsToMeters,
                    joint->localAnchorA.y * pixelsToMeters};
                definition.localAnchorB = {joint->localAnchorB.x * pixelsToMeters,
                    joint->localAnchorB.y * pixelsToMeters};
                definition.enableLimit = joint->enableLimit;
                definition.lowerAngle = joint->lowerAngle;
                definition.upperAngle = joint->upperAngle;
                definition.enableMotor = joint->enableMotor;
                definition.motorSpeed = joint->motorSpeed;
                definition.maxMotorTorque = joint->maxMotorTorque;
                definition.collideConnected = joint->collideConnected;
                if (!m_physicsWorld->CreateRevoluteJoint(definition))
                    AddPhysicsDiagnostic("Entity " + std::to_string(entityId) +
                        " could not create its RevoluteJoint2D.");
            }
        }
        if (const auto* joint = entity->GetComponent<DistanceJoint2D>())
        {
            const auto targetBody = m_physicsBodies.find(joint->connectedEntity);
            if (joint->connectedEntity == entityId || ownerBody == m_physicsBodies.end() ||
                targetBody == m_physicsBodies.end())
            {
                AddPhysicsDiagnostic("Entity " + std::to_string(entityId) +
                    " has a DistanceJoint2D with a missing, self, disabled, or invalid body reference.");
            }
            else
            {
                PhysicsDistanceJointDefinition2D definition;
                definition.bodyA = ownerBody->second;
                definition.bodyB = targetBody->second;
                definition.localAnchorA = {joint->localAnchorA.x * pixelsToMeters,
                    joint->localAnchorA.y * pixelsToMeters};
                definition.localAnchorB = {joint->localAnchorB.x * pixelsToMeters,
                    joint->localAnchorB.y * pixelsToMeters};
                definition.length = joint->length * pixelsToMeters;
                definition.collideConnected = joint->collideConnected;
                if (!m_physicsWorld->CreateDistanceJoint(definition))
                    AddPhysicsDiagnostic("Entity " + std::to_string(entityId) +
                        " could not create its DistanceJoint2D.");
            }
        }
    }
}

void Scene::DestroyPhysicsWorld() noexcept
{
    m_physicsBodies.clear();
    m_physicsBodyEntityIds.clear();
    m_physicsBodyConfigs.clear();
    m_physicsInterpolation.clear();
    m_physicsContactEvents.clear();
    m_activeContactCounts.clear();
    m_physicsWorld.reset();
    m_physicsAccumulator = 0.0F;
}

void Scene::StepPhysics(float deltaSeconds) noexcept
{
    if (m_physicsWorld == nullptr || !m_physicsWorld->IsValid()) return;
    constexpr float fixedTimeStep = kPhysicsFixedTimeStep;
    constexpr float maxFrameDelta = 0.25F;
    constexpr int maxStepsPerFrame = 8;
    constexpr float maxAccumulatedTime = fixedTimeStep * static_cast<float>(maxStepsPerFrame);
    constexpr float metersToPixels = 100.0F;

    for (const auto& [entityId, handle] : m_physicsBodies)
    {
        const Entity* entity = FindEntity(entityId);
        if (entity == nullptr) continue;
        const auto config = m_physicsBodyConfigs.find(entityId);
        PhysicsBody2D* bodyConfig = config != m_physicsBodyConfigs.end() ? config->second : nullptr;
        if (bodyConfig == nullptr) continue;

        const Transform2D transform = GetWorldTransform(entityId).value_or(entity->GetTransform());
        const Vector2 physicsOrigin = GetPhysicsOriginPosition(transform, entity->GetRenderComponent());
        const PhysicsTransform2D desired{
            {physicsOrigin.x / metersToPixels, physicsOrigin.y / metersToPixels},
            transform.rotation
        };

        if (bodyConfig->type == PhysicsBodyType2D::Static ||
            bodyConfig->type == PhysicsBodyType2D::Kinematic)
        {
            (void)m_physicsWorld->SetBodyTransform(handle, desired);
        }
        else if (bodyConfig->type == PhysicsBodyType2D::Dynamic)
        {
            // Gameplay/scripts may directly edit a dynamic Entity transform.
            // Only teleport when the Entity actually diverged from the last
            // physics transform; otherwise simulation remains authoritative.
            const auto bodyTransform = m_physicsWorld->GetBodyTransform(handle);
            if (bodyTransform &&
                (std::abs(bodyTransform->position.x - desired.position.x) > 0.0001F ||
                 std::abs(bodyTransform->position.y - desired.position.y) > 0.0001F ||
                 std::abs(bodyTransform->rotation - desired.rotation) > 0.0001F))
            {
                (void)m_physicsWorld->SetBodyTransform(handle, desired);
                if (auto state = m_physicsInterpolation.find(entityId);
                    state != m_physicsInterpolation.end())
                    state->second = {desired, desired};
            }
        }
    }

    const float safeDelta = std::clamp(deltaSeconds, 0.0F, maxFrameDelta);
    m_physicsAccumulator = std::min(m_physicsAccumulator + safeDelta, maxAccumulatedTime);
    int steps = 0;
    while (m_physicsAccumulator >= fixedTimeStep && steps < maxStepsPerFrame)
    {
        if (!m_physicsWorld->Step(fixedTimeStep, 4))
        {
            AddPhysicsDiagnostic("PhysicsWorld failed to advance a simulation step.");
            break;
        }
        for (auto& [entityId, state] : m_physicsInterpolation)
        {
            const auto body = m_physicsBodies.find(entityId);
            if (body == m_physicsBodies.end()) continue;
            const auto transform = m_physicsWorld->GetBodyTransform(body->second);
            if (!transform) continue;
            state.previous = state.current;
            state.current = *transform;
        }
        for (const PhysicsContactEvent2D& event : m_physicsWorld->ConsumeContactEvents())
        {
            const auto entityAIt = m_physicsBodyEntityIds.find(event.bodyA.value);
            const auto entityBIt = m_physicsBodyEntityIds.find(event.bodyB.value);
            const EntityId entityA = entityAIt != m_physicsBodyEntityIds.end() ? entityAIt->second : 0;
            const EntityId entityB = entityBIt != m_physicsBodyEntityIds.end() ? entityBIt->second : 0;
            if (entityA == 0 || entityB == 0) continue;
            const std::pair<EntityId, EntityId> entityPair{
                std::min(entityA, entityB), std::max(entityA, entityB)};
            if (event.type == PhysicsContactEventType2D::Begin)
            {
                std::size_t& activeCount = m_activeContactCounts[entityPair];
                if (activeCount == 0)
                    m_physicsContactEvents.push_back({SceneContactEventType2D::Begin,
                        entityPair.first, entityPair.second});
                ++activeCount;
            }
            else
            {
                const auto active = m_activeContactCounts.find(entityPair);
                if (active == m_activeContactCounts.end()) continue;
                if (active->second > 0) --active->second;
                if (active->second == 0)
                {
                    m_physicsContactEvents.push_back({SceneContactEventType2D::End,
                        entityPair.first, entityPair.second});
                    m_activeContactCounts.erase(active);
                }
            }
        }
        m_physicsAccumulator -= fixedTimeStep;
        ++steps;
    }

    for (const auto& [entityId, handle] : m_physicsBodies)
    {
        Entity* entity = FindEntity(entityId);
        if (entity == nullptr) continue;
        const auto config = m_physicsBodyConfigs.find(entityId);
        PhysicsBody2D* bodyConfig = config != m_physicsBodyConfigs.end() ? config->second : nullptr;
        if (bodyConfig == nullptr || bodyConfig->type != PhysicsBodyType2D::Dynamic) continue;
        const auto transform = m_physicsWorld->GetBodyTransform(handle);
        if (!transform.has_value()) continue;
        Transform2D world = GetWorldTransform(entityId).value_or(entity->GetTransform());
        world.rotation = transform->rotation;
        const Vector2 offset = GetRenderBodyOriginOffset(world, entity->GetRenderComponent());
        world.position = {transform->position.x * metersToPixels - offset.x,
            transform->position.y * metersToPixels - offset.y};
        (void)SetWorldTransform(entityId, world);
    }
}

std::optional<SceneRaycastHit2D> Scene::RaycastClosest(
    Vector2 origin, Vector2 translation, const PhysicsQueryFilter2D& filter) const
{
    if (!m_started || m_physicsWorld == nullptr) return std::nullopt;
    constexpr float scale = 0.01F;
    const auto hit = m_physicsWorld->RaycastClosest(
        {origin.x * scale, origin.y * scale},
        {translation.x * scale, translation.y * scale}, filter);
    if (!hit) return std::nullopt;
    const auto entity = m_physicsBodyEntityIds.find(hit->body.value);
    if (entity == m_physicsBodyEntityIds.end()) return std::nullopt;
    constexpr float inverseScale = 100.0F;
    return SceneRaycastHit2D{entity->second,
        {hit->point.x * inverseScale, hit->point.y * inverseScale}, hit->normal, hit->fraction};
}

std::vector<EntityId> Scene::OverlapAABB(
    Vector2 lowerBound, Vector2 upperBound, const PhysicsQueryFilter2D& filter) const
{
    if (!m_started || m_physicsWorld == nullptr) return {};
    constexpr float scale = 0.01F;
    const auto bodies = m_physicsWorld->OverlapAABB(
        {lowerBound.x * scale, lowerBound.y * scale},
        {upperBound.x * scale, upperBound.y * scale}, filter);
    std::vector<EntityId> entities;
    for (const auto body : bodies)
    {
        const auto entity = m_physicsBodyEntityIds.find(body.value);
        if (entity != m_physicsBodyEntityIds.end()) entities.push_back(entity->second);
    }
    std::sort(entities.begin(), entities.end());
    entities.erase(std::unique(entities.begin(), entities.end()), entities.end());
    return entities;
}

void Scene::Start(AudioEngine* audioEngine, const AssetRegistry* assets,
    ScriptRuntime* scriptRuntime) noexcept
{
    if (m_started || m_starting || m_stopping) return;
    m_started = true;
    m_starting = true;
    m_elapsedSeconds = 0.0F;
    m_stopRequested = false;
    m_audioEngine = audioEngine;
    m_scriptDiagnostics.clear();
    m_componentDiagnostics.clear();
    m_loggedComponentDiagnostics = 0;
    m_scriptRuntime = scriptRuntime;
    if (m_scriptRuntime != nullptr)
    {
        m_scriptRuntime->SetSceneContext(this);
        m_scriptRuntime->SetLogger(m_logger);
        try
        {
            m_scriptRuntimeInitialized = m_scriptRuntime->Initialize(&m_scriptDiagnostics.emplace_back());
            if (!m_scriptRuntimeInitialized)
            {
                if (m_scriptDiagnostics.back().empty())
                    m_scriptDiagnostics.back() = "ScriptRuntime initialization failed.";
                m_scriptRuntime = nullptr;
            }
            else if (m_scriptDiagnostics.back().empty())
                m_scriptDiagnostics.pop_back();
        }
        catch (const std::exception& exception)
        {
            m_scriptDiagnostics.push_back(std::string("ScriptRuntime initialization threw: ") + exception.what());
            m_scriptRuntime = nullptr;
        }
        catch (...)
        {
            m_scriptDiagnostics.push_back("ScriptRuntime initialization threw an unknown exception.");
            m_scriptRuntime = nullptr;
        }
    }

    // A lifecycle callback may request Stop(). Finish the current Entity's
    // OnCreate sequence, but do not start later Entities or build runtime systems.
    if (!m_stopRequested)
    {
        for (auto& [id, entity] : m_entities)
        {
            (void)id;
            entity->StartComponents(m_componentDiagnostics);
            if (m_stopRequested) break;
        }
    }
    if (!m_stopRequested)
    {
        BuildPhysicsWorld();
        BuildAudioSources(assets);
        BuildScriptInstances();
    }
    FlushDiagnosticsToLogger();
    m_starting = false;
    if (m_stopRequested) Stop();
}


void Scene::BuildScriptInstances() noexcept
{
    if (m_scriptRuntime == nullptr || !m_scriptRuntimeInitialized) return;
    for (auto& [entityId, entity] : m_entities)
    {
        if (!entity->IsActive()) continue;
        for (const auto& base : entity->GetComponents())
        {
            auto* component = dynamic_cast<ScriptComponent*>(base.get());
            if (component == nullptr || !component->enabled) continue;
            if (!component->IsConfigurationValid())
            {
                m_scriptDiagnostics.push_back("Entity \"" + entity->GetName() + "\" (" + std::to_string(entityId) +
                    ") has an invalid ScriptComponent configuration.");
                continue;
            }
            if (component->scriptAssetId.empty()) continue;
            try
            {
                std::string error;
                const auto instance = m_scriptRuntime->CreateInstance(*component, *entity, &error);
                if (!instance || !static_cast<bool>(*instance))
                {
                    m_scriptDiagnostics.push_back("Entity \"" + entity->GetName() + "\" (" + std::to_string(entityId) +
                        ") could not create script '" + component->scriptAssetId + "': " +
                        (error.empty() ? "backend returned no instance." : error));
                    continue;
                }
                if (!m_scriptRuntime->InvokeOnCreate(*instance, *entity, &error))
                {
                    m_scriptRuntime->InvokeOnDestroy(*instance, *entity);
                    m_scriptDiagnostics.push_back("Entity \"" + entity->GetName() + "\" (" + std::to_string(entityId) +
                        ") OnCreate failed for script '" + component->scriptAssetId + "': " +
                        (error.empty() ? "backend reported failure." : error));
                    continue;
                }
                m_scriptInstances.push_back({entityId, component, *instance, false});
            }
            catch (const std::exception& exception)
            {
                m_scriptDiagnostics.push_back("Entity \"" + entity->GetName() + "\" (" + std::to_string(entityId) +
                    ") script setup threw: " + exception.what());
            }
            catch (...)
            {
                m_scriptDiagnostics.push_back("Entity \"" + entity->GetName() + "\" (" + std::to_string(entityId) +
                    ") script setup threw an unknown exception.");
            }
        }
    }
}

void Scene::UpdateScriptInstances(float deltaSeconds, const InputActionState& input) noexcept
{
    if (m_scriptRuntime == nullptr) return;
    for (auto& instance : m_scriptInstances)
    {
        if (instance.faulted || instance.component == nullptr || !instance.component->enabled) continue;
        Entity* entity = FindEntity(instance.entity);
        if (entity == nullptr || !entity->IsActive()) continue;
        try
        {
            std::string error;
            const ScriptExecutionContext context{*entity, deltaSeconds, input};
            if (!m_scriptRuntime->InvokeOnUpdate(instance.handle, context, &error))
            {
                instance.faulted = true;
                m_scriptDiagnostics.push_back("Entity \"" + entity->GetName() + "\" (" + std::to_string(instance.entity) +
                    ") script '" + instance.component->scriptAssetId + "' OnUpdate failed: " +
                    (error.empty() ? "backend reported failure; instance disabled." : error));
            }
        }
        catch (const std::exception& exception)
        {
            instance.faulted = true;
            m_scriptDiagnostics.push_back("Entity " + std::to_string(instance.entity) +
                " script OnUpdate threw: " + exception.what());
        }
        catch (...)
        {
            instance.faulted = true;
            m_scriptDiagnostics.push_back("Entity " + std::to_string(instance.entity) +
                " script OnUpdate threw an unknown exception.");
        }
    }
}

void Scene::DestroyScriptInstances() noexcept
{
    if (m_scriptRuntime != nullptr)
    {
        for (auto it = m_scriptInstances.rbegin(); it != m_scriptInstances.rend(); ++it)
        {
            if (Entity* entity = FindEntity(it->entity))
                m_scriptRuntime->InvokeOnDestroy(it->handle, *entity);
        }
    }
    m_scriptInstances.clear();
    if (m_scriptRuntime != nullptr && m_scriptRuntimeInitialized)
        m_scriptRuntime->Shutdown();
    if (m_scriptRuntime != nullptr)
    {
        m_scriptRuntime->SetSceneContext(nullptr);
        m_scriptRuntime->SetLogger(nullptr);
    }
    m_scriptRuntime = nullptr;
    m_scriptRuntimeInitialized = false;
}

void Scene::BuildAudioSources(const AssetRegistry* assets) noexcept
{
    m_audioDiagnostics.clear();

    for (const auto& [entityId, entity] : m_entities)
    {
        const auto* source = entity->GetComponent<AudioSource2D>();
        if (source == nullptr || !source->enabled || !entity->IsActive()) continue;
        if (m_audioEngine == nullptr)
        {
            m_audioDiagnostics.push_back("AudioEngine was not supplied; Entity " +
                std::to_string(entityId) + " audio was skipped.");
            continue;
        }
        if (!source->IsConfigurationValid() || source->audioAssetId.empty())
        {
            m_audioDiagnostics.push_back("Entity " + std::to_string(entityId) +
                " has an invalid AudioSource2D configuration.");
            continue;
        }
        if (!m_audioEngine->IsInitialized())
        {
            m_audioDiagnostics.push_back("AudioEngine is unavailable; Entity " +
                std::to_string(entityId) + " audio was skipped.");
            continue;
        }
        if (assets == nullptr)
        {
            m_audioDiagnostics.push_back("No AssetRegistry was supplied; Entity " +
                std::to_string(entityId) + " audio was skipped.");
            continue;
        }

        const AssetMetadata* metadata = assets->Find(source->audioAssetId);
        if (metadata == nullptr || metadata->type != AssetType::Audio)
        {
            m_audioDiagnostics.push_back("Entity " + std::to_string(entityId) +
                " references a missing or non-Audio asset: " + source->audioAssetId);
            continue;
        }
        const auto resolvedPath = assets->GetDirectory().Resolve(metadata->source);
        if (!resolvedPath)
        {
            m_audioDiagnostics.push_back("Entity " + std::to_string(entityId) +
                " references an unsafe Audio asset path.");
            continue;
        }

        const AudioSoundHandle sound = m_audioEngine->LoadSound(*resolvedPath, source->streaming);
        if (!sound)
        {
            m_audioDiagnostics.push_back("Entity " + std::to_string(entityId) +
                " could not load Audio asset: " + source->audioAssetId);
            continue;
        }
        if (!m_audioEngine->SetVolume(sound, source->volume) ||
            !m_audioEngine->SetLooping(sound, source->loop) ||
            (source->playOnStart && !m_audioEngine->Play(sound)))
        {
            (void)m_audioEngine->UnloadSound(sound);
            m_audioDiagnostics.push_back("Entity " + std::to_string(entityId) +
                " could not configure or start its AudioSource2D.");
            continue;
        }
        m_audioSources.emplace(entityId, sound);
    }
}

void Scene::DestroyAudioSources() noexcept
{
    if (m_audioEngine != nullptr)
    {
        for (const auto& [entityId, sound] : m_audioSources)
        {
            (void)entityId;
            (void)m_audioEngine->Stop(sound);
            (void)m_audioEngine->UnloadSound(sound);
        }
    }
    m_audioSources.clear();
    m_audioEngine = nullptr;
}

bool Scene::PlayAudioSource(EntityId entity) noexcept
{
    const auto it = m_audioSources.find(entity);
    return it != m_audioSources.end() && m_audioEngine != nullptr &&
        m_audioEngine->SeekToStart(it->second) && m_audioEngine->Play(it->second);
}

bool Scene::StopAudioSource(EntityId entity) noexcept
{
    const auto it = m_audioSources.find(entity);
    return it != m_audioSources.end() && m_audioEngine != nullptr &&
        m_audioEngine->Stop(it->second);
}

bool Scene::IsAudioSourcePlaying(EntityId entity) const noexcept
{
    const auto it = m_audioSources.find(entity);
    return it != m_audioSources.end() && m_audioEngine != nullptr &&
        m_audioEngine->IsPlaying(it->second);
}

bool Scene::DispatchUIButtonClicked(EntityId entityId) noexcept
{
    if (!m_started || m_updating || m_stopping) return false;
    Entity* entity = FindEntity(entityId);
    if (entity == nullptr || !entity->IsActive()) return false;

    const auto* button = entity->GetComponent<UIButton2D>();
    if (button == nullptr || !button->enabled || !button->interactable ||
        !button->IsConfigurationValid())
        return false;

    // Treat click delivery like an update callback: Stop() is deferred until
    // every active callback has unwound, so script VM and component storage stay valid.
    m_updating = true;
    entity->DispatchUIButtonClicked(m_componentDiagnostics);

    if (!m_stopRequested && m_scriptRuntime != nullptr)
    {
        for (auto& instance : m_scriptInstances)
        {
            if (instance.entity != entityId || instance.faulted ||
                instance.component == nullptr || !instance.component->enabled)
                continue;
            try
            {
                std::string error;
                if (!m_scriptRuntime->InvokeOnUIButtonClicked(instance.handle, &error))
                {
                    instance.faulted = true;
                    m_scriptDiagnostics.push_back("Entity \"" + entity->GetName() + "\" (" +
                        std::to_string(entityId) + ") script '" + instance.component->scriptAssetId +
                        "' OnUIButtonClicked failed: " +
                        (error.empty() ? "backend reported failure; instance disabled." : error));
                }
            }
            catch (const std::exception& exception)
            {
                instance.faulted = true;
                m_scriptDiagnostics.push_back("Entity " + std::to_string(entityId) +
                    " script OnUIButtonClicked threw: " + exception.what());
            }
            catch (...)
            {
                instance.faulted = true;
                m_scriptDiagnostics.push_back("Entity " + std::to_string(entityId) +
                    " script OnUIButtonClicked threw an unknown exception.");
            }
            if (m_stopRequested) break;
        }
    }

    m_updating = false;
    FlushDiagnosticsToLogger();
    if (m_stopRequested) Stop();
    return true;
}

void Scene::Update(float deltaSeconds) noexcept
{
    UpdateInternal(deltaSeconds, nullptr);
}

void Scene::Update(float deltaSeconds, const InputActionState& input) noexcept
{
    UpdateInternal(deltaSeconds, &input);
}

void Scene::UpdateInternal(float deltaSeconds, const InputActionState* input) noexcept
{
    if (!m_started || m_starting || m_updating || m_stopping || !std::isfinite(deltaSeconds))
        return;
    m_updating = true;
    const float safeDeltaSeconds = std::max(0.0F, deltaSeconds);
    m_elapsedSeconds += safeDeltaSeconds;
    static const InputActionState emptyInput{};
    const InputActionState& scriptInput = input != nullptr ? *input : emptyInput;
    for (auto& [id, entity] : m_entities)
    {
        (void)id;
        if (!entity->IsActive()) continue;
        if (input != nullptr) entity->UpdateComponents(safeDeltaSeconds, *input, m_componentDiagnostics);
        else entity->UpdateComponents(safeDeltaSeconds, m_componentDiagnostics);
        if (m_stopRequested) break;
    }
    if (!m_stopRequested)
    {
        UpdateScriptInstances(safeDeltaSeconds, scriptInput);
        m_physicsContactEvents.clear();
        StepPhysics(safeDeltaSeconds);
    }
    FlushDiagnosticsToLogger();
    m_updating = false;
    if (m_stopRequested) Stop();
}

void Scene::Stop() noexcept
{
    if (!m_started || m_stopping) return;
    if (m_starting || m_updating)
    {
        m_stopRequested = true;
        return;
    }

    m_stopping = true;
    m_stopRequested = false;
    DestroyScriptInstances();
    DestroyAudioSources();
    DestroyPhysicsWorld();
    for (auto it = m_entities.rbegin(); it != m_entities.rend(); ++it)
        it->second->DestroyComponents(m_componentDiagnostics);
    FlushDiagnosticsToLogger();
    m_started = false;
    m_stopping = false;
    m_stopRequested = false;
    if (m_clearRequested)
    {
        m_entities.clear();
        m_clearRequested = false;
    }
}

Entity& Scene::CreateEntity(std::string name)
{
    if (m_started)
        throw std::logic_error("Entities cannot be created while their Scene is running.");
    if (m_nextEntityId == 0)
        throw std::overflow_error("Scene entity ID space has been exhausted.");

    const EntityId id = m_nextEntityId++;
    auto entity = std::unique_ptr<Entity>(new Entity(id, std::move(name)));
    Entity& result = *entity;
    m_entities.emplace(id, std::move(entity));
    return result;
}

bool Scene::DestroyEntity(EntityId id)
{
    if (m_started)
        throw std::logic_error("Entities cannot be destroyed while their Scene is running.");
    const auto found = m_entities.find(id);
    if (found == m_entities.end()) return false;

    // Deleting an Entity never implicitly deletes its descendants. Direct children
    // become roots while retaining their current world-space transforms.
    for (auto& [childId, entity] : m_entities)
    {
        (void)childId;
        if (entity->m_parentId == id)
        {
            const auto world = GetWorldTransform(entity->m_id);
            entity->m_parentId = 0;
            if (world) entity->m_transform = *world;
        }
    }
    m_entities.erase(found);
    return true;
}

Entity* Scene::DuplicateEntity(EntityId id)
{
    const Entity* source = FindEntity(id);
    if (source == nullptr) return nullptr;

    Entity& duplicate = CreateEntity(source->GetName() + " Copy");
    duplicate.m_transform = source->m_transform;
    duplicate.m_renderComponent = source->m_renderComponent;
    duplicate.m_movementComponent = source->m_movementComponent;
    duplicate.m_active = source->m_active;
    source->CopyComponentsTo(duplicate);
    return &duplicate;
}

Entity* Scene::FindEntity(EntityId id)
{
    const auto it = m_entities.find(id);
    return it != m_entities.end() ? it->second.get() : nullptr;
}

const Entity* Scene::FindEntity(EntityId id) const
{
    const auto it = m_entities.find(id);
    return it != m_entities.end() ? it->second.get() : nullptr;
}

std::vector<EntityId> Scene::GetEntityIds() const
{
    std::vector<EntityId> ids;
    ids.reserve(m_entities.size());
    for (const auto& [id, entity] : m_entities)
    {
        (void)entity;
        ids.push_back(id);
    }
    return ids;
}

bool Scene::SetParent(EntityId child, EntityId parent, bool keepWorldTransform)
{
    if (m_started)
        throw std::logic_error("Entity hierarchy cannot be changed while its Scene is running.");
    const auto childIt = m_entities.find(child);
    if (childIt == m_entities.end() || child == parent) return false;
    if (parent != 0 && !m_entities.contains(parent)) return false;

    // Walk upward from the proposed parent. Reaching child would introduce a cycle.
    EntityId ancestor = parent;
    while (ancestor != 0)
    {
        if (ancestor == child) return false;
        const auto ancestorIt = m_entities.find(ancestor);
        if (ancestorIt == m_entities.end()) return false;
        ancestor = ancestorIt->second->m_parentId;
    }

    const auto previousWorld = keepWorldTransform ? GetWorldTransform(child) : std::nullopt;
    if (keepWorldTransform && parent != 0)
    {
        const auto parentWorld = GetWorldTransform(parent);
        constexpr float minimumScale = 0.000001F;
        if (!parentWorld || std::abs(parentWorld->scale.x) < minimumScale ||
            std::abs(parentWorld->scale.y) < minimumScale) return false;
    }

    childIt->second->m_parentId = parent;
    if (previousWorld && !SetWorldTransform(child, *previousWorld))
        return false;
    return true;
}

std::optional<Transform2D> Scene::GetWorldTransform(EntityId id) const
{
    const Entity* entity = FindEntity(id);
    if (entity == nullptr) return std::nullopt;

    // Keep the original root-to-leaf composition order. A fixed stack array
    // avoids heap allocation while bounding malformed or excessively deep chains.
    std::array<const Entity*, kMaximumHierarchyDepth> chain{};
    std::size_t count = 0;
    for (const Entity* current = entity; current != nullptr;)
    {
        if (count >= chain.size()) return std::nullopt;
        chain[count++] = current;
        if (current->m_parentId == 0) break;
        current = FindEntity(current->m_parentId);
        if (current == nullptr) return std::nullopt;
    }

    Transform2D world = chain[count - 1]->m_transform;
    while (count > 1)
    {
        --count;
        world = CombineTransforms(world, chain[count - 1]->m_transform);
    }
    return world;
}

float Scene::GetPhysicsInterpolationAlpha() const noexcept
{
    return std::clamp(m_physicsAccumulator / kPhysicsFixedTimeStep, 0.0F, 1.0F);
}

std::optional<Transform2D> Scene::GetRenderWorldTransform(EntityId id) const
{
    auto world = GetWorldTransform(id);
    if (!world || !m_physicsInterpolationEnabled) return world;
    const auto state = m_physicsInterpolation.find(id);
    if (state == m_physicsInterpolation.end()) return world;

    const float alpha = GetPhysicsInterpolationAlpha();
    const PhysicsTransform2D& previous = state->second.previous;
    const PhysicsTransform2D& current = state->second.current;
    world->position = {
        (previous.position.x + (current.position.x - previous.position.x) * alpha) * 100.0F,
        (previous.position.y + (current.position.y - previous.position.y) * alpha) * 100.0F
    };
    const float angleDelta = std::remainder(
        current.rotation - previous.rotation, 2.0F * kPhysicsInterpolationPi);
    world->rotation = previous.rotation + angleDelta * alpha;
    if (const Entity* entity = FindEntity(id))
        world->position = world->position - GetRenderBodyOriginOffset(*world, entity->GetRenderComponent());
    return world;
}

bool Scene::SetWorldTransform(EntityId id, const Transform2D& worldTransform)
{
    const auto found = m_entities.find(id);
    if (found == m_entities.end()) return false;
    if (found->second->m_parentId == 0)
    {
        found->second->m_transform = worldTransform;
        return true;
    }

    const auto parentWorld = GetWorldTransform(found->second->m_parentId);
    constexpr float minimumScale = 0.000001F;
    if (!parentWorld || std::abs(parentWorld->scale.x) < minimumScale ||
        std::abs(parentWorld->scale.y) < minimumScale) return false;

    Transform2D local;
    local.scale = {worldTransform.scale.x / parentWorld->scale.x,
        worldTransform.scale.y / parentWorld->scale.y};
    local.rotation = worldTransform.rotation - parentWorld->rotation;
    const Vector2 offset = worldTransform.position - parentWorld->position;
    const Vector2 unrotated = RotateVector(offset, -parentWorld->rotation);
    local.position = {unrotated.x / parentWorld->scale.x,
        unrotated.y / parentWorld->scale.y};
    found->second->m_transform = local;
    return true;
}

std::vector<EntityId> Scene::GetChildren(EntityId parent) const
{
    std::vector<EntityId> children;
    if (parent != 0 && !m_entities.contains(parent)) return children;
    for (const auto& [id, entity] : m_entities)
        if (entity->m_parentId == parent && id != parent) children.push_back(id);
    return children;
}

std::vector<EntityId> Scene::GetRootEntityIds() const
{
    return GetChildren(0);
}

Scene Scene::Clone() const
{
    if (m_started)
        throw std::logic_error("A running Scene must be stopped before it can be cloned.");

    Scene clone(m_name);
    clone.m_nextEntityId = m_nextEntityId;
    clone.m_physicsInterpolationEnabled = m_physicsInterpolationEnabled;
    for (const auto& [id, entity] : m_entities)
    {
        auto copiedEntity = std::unique_ptr<Entity>(new Entity(id, entity->m_name));
        copiedEntity->m_transform = entity->m_transform;
        copiedEntity->m_renderComponent = entity->m_renderComponent;
        copiedEntity->m_movementComponent = entity->m_movementComponent;
        copiedEntity->m_active = entity->m_active;
        copiedEntity->m_parentId = entity->m_parentId;
        entity->CopyComponentsTo(*copiedEntity);
        clone.m_entities.emplace(id, std::move(copiedEntity));
    }
    return clone;
}

void Scene::Clear()
{
    if (m_starting || m_updating || m_stopping)
    {
        m_clearRequested = true;
        Stop();
        return;
    }
    Stop();
    m_entities.clear();
}
} // namespace ember
