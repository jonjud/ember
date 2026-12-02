#include "Editor/EditorEntityOperationsController.hpp"

namespace ember
{
EntityId EditorEntityOperationsController::Create(
    Scene& scene, EntitySelection& selection) const
{
    Entity& entity = scene.CreateEntity("Entity");
    selection.SelectOnly(entity.GetId());
    return entity.GetId();
}

std::vector<EntityId> EditorEntityOperationsController::Duplicate(
    Scene& scene, EntitySelection& selection) const
{
    const std::vector<EntityId> sourceIds = selection.GetIds();
    std::vector<EntityId> duplicateIds;
    duplicateIds.reserve(sourceIds.size());
    for (EntityId id : sourceIds)
    {
        if (Entity* duplicate = scene.DuplicateEntity(id))
            duplicateIds.push_back(duplicate->GetId());
    }

    if (!duplicateIds.empty())
        selection.SelectAll(duplicateIds);
    return duplicateIds;
}

std::size_t EditorEntityOperationsController::Delete(
    Scene& scene, EntitySelection& selection) const
{
    const std::vector<EntityId> selectedIds = selection.GetIds();
    std::size_t deletedCount = 0;
    for (EntityId id : selectedIds)
        if (scene.DestroyEntity(id)) ++deletedCount;

    if (deletedCount != 0)
        selection.Clear();
    return deletedCount;
}

void EditorEntityOperationsController::SelectAll(
    Scene& scene, EntitySelection& selection) const
{
    selection.SelectAll(scene.GetEntityIds());
}

void EditorEntityOperationsController::Prune(
    Scene& scene, EntitySelection& selection) const
{
    selection.Prune([&scene](EntityId id) { return scene.FindEntity(id) != nullptr; });
}
} // namespace ember
