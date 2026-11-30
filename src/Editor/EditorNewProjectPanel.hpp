#pragma once

#include "Editor/EditorContext.hpp"

#include <functional>

namespace ember
{
struct ProjectTemplateResult;

class EditorNewProjectPanel
{
public:
    void Draw(EditorContext& context, char (&projectName)[128],
        char (&projectDirectory)[1024], int& selectedTemplate,
        bool sceneDirty, bool scriptDirty,
        const std::function<void(const ProjectTemplateResult&)>& onProjectCreated);
};
} // namespace ember
