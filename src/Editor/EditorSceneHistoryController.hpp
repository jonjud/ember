#pragma once

#include "Editor/SceneUndoHistory.hpp"
#include "Engine/Scene/Scene.hpp"

#include <optional>
#include <string>

namespace ember
{
class ComponentRegistry;

// Owns serialized Scene history and the transactional restore of snapshots.
// EditorApplication remains responsible for UI state, logging, and selection.
class EditorSceneHistoryController
{
public:
    [[nodiscard]] bool Record(const Scene& scene, const ComponentRegistry& registry,
        std::string& error);
    [[nodiscard]] bool Reset(const Scene& scene, const ComponentRegistry& registry,
        bool markClean, std::string& error);
    [[nodiscard]] bool MarkClean(const Scene& scene, const ComponentRegistry& registry,
        std::string& error);

    [[nodiscard]] std::optional<Scene> Undo(const ComponentRegistry& registry,
        std::string& error);
    [[nodiscard]] std::optional<Scene> Redo(const ComponentRegistry& registry,
        std::string& error);

    [[nodiscard]] bool CanUndo() const noexcept { return m_history.CanUndo(); }
    [[nodiscard]] bool CanRedo() const noexcept { return m_history.CanRedo(); }
    [[nodiscard]] bool IsClean() const noexcept { return m_history.IsClean(); }

private:
    SceneUndoHistory m_history;
};
} // namespace ember
