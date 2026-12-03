#pragma once

#include "Editor/EditorContext.hpp"

#include <functional>
#include <string>

namespace ember
{
class EditorInspectorPanel
{
public:
    using HelpCallback = std::function<void(const std::string&)>;
    using DirtyCallback = std::function<void()>;
    using EditCallback = std::function<void(bool)>;

    static void Draw(
        EditorContext& context,
        EntityId& selectedEntity,
        const HelpCallback& openContextualHelp,
        const DirtyCallback& markSceneDirty,
        const EditCallback& trackInspectorEdit);

    static void DrawMultiSelection(
        EditorContext& context,
        Scene& activeScene,
        const HelpCallback& openContextualHelp,
        const DirtyCallback& markSceneDirty,
        const EditCallback& trackInspectorEdit);
};
} // namespace ember
