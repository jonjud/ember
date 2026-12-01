#include "Editor/EditorSceneHistoryController.hpp"

#include "Engine/Scene/ComponentRegistry.hpp"
#include "Engine/Scene/SceneSerializer.hpp"

#include <utility>

namespace ember
{
bool EditorSceneHistoryController::Record(const Scene& scene,
    const ComponentRegistry& registry, std::string& error)
{
    std::string snapshot;
    if (!SceneSerializer::SerializeToString(scene, snapshot, &error, &registry))
        return false;

    if (m_history.GetEntryCount() == 0)
        m_history.Reset(std::move(snapshot));
    else
        (void)m_history.Record(std::move(snapshot));
    return true;
}

bool EditorSceneHistoryController::Reset(const Scene& scene,
    const ComponentRegistry& registry, bool markClean, std::string& error)
{
    std::string snapshot;
    if (!SceneSerializer::SerializeToString(scene, snapshot, &error, &registry))
    {
        m_history.Reset({});
        return false;
    }

    m_history.Reset(snapshot);
    if (markClean)
        (void)m_history.MarkClean(snapshot);
    return true;
}

bool EditorSceneHistoryController::MarkClean(const Scene& scene,
    const ComponentRegistry& registry, std::string& error)
{
    std::string snapshot;
    if (!SceneSerializer::SerializeToString(scene, snapshot, &error, &registry))
        return false;
    return m_history.MarkClean(snapshot);
}

std::optional<Scene> EditorSceneHistoryController::Undo(
    const ComponentRegistry& registry, std::string& error)
{
    const std::string* snapshot = m_history.Undo();
    if (snapshot == nullptr)
        return std::nullopt;

    Scene restored;
    if (!SceneSerializer::LoadFromString(restored, *snapshot, &error, &registry))
    {
        (void)m_history.Redo();
        return std::nullopt;
    }
    return restored;
}

std::optional<Scene> EditorSceneHistoryController::Redo(
    const ComponentRegistry& registry, std::string& error)
{
    const std::string* snapshot = m_history.Redo();
    if (snapshot == nullptr)
        return std::nullopt;

    Scene restored;
    if (!SceneSerializer::LoadFromString(restored, *snapshot, &error, &registry))
    {
        (void)m_history.Undo();
        return std::nullopt;
    }
    return restored;
}
} // namespace ember
