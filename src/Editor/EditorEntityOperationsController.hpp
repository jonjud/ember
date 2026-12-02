#pragma once

#include "Editor/EntitySelection.hpp"
#include "Engine/Scene/Scene.hpp"

#include <cstddef>
#include <vector>

namespace ember
{
// Owns Scene entity mutations that are initiated by Editor selection commands.
// EditorApplication remains responsible for play-mode guards, dirty state and UI feedback.
class EditorEntityOperationsController
{
public:
    [[nodiscard]] EntityId Create(Scene& scene, EntitySelection& selection) const;
    [[nodiscard]] std::vector<EntityId> Duplicate(
        Scene& scene, EntitySelection& selection) const;
    [[nodiscard]] std::size_t Delete(Scene& scene, EntitySelection& selection) const;
    void SelectAll(Scene& scene, EntitySelection& selection) const;
    void Prune(Scene& scene, EntitySelection& selection) const;
};
} // namespace ember
