#pragma once

#include "Editor/EditorContext.hpp"

#include <functional>

namespace ember
{
class EditorSceneHierarchyPanel
{
public:
    void Draw(EditorContext& context, EntityId& selectedEntity, bool sceneDirty,
        const std::function<void()>& createEntity,
        const std::function<void()>& markSceneDirty,
        const std::function<void()>& duplicateSelectedEntity,
        const std::function<void()>& deleteSelectedEntity);
};
} // namespace ember
