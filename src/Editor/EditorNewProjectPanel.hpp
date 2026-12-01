#pragma once

#include "Editor/EditorContext.hpp"
#include "Engine/Project/ProjectTemplateService.hpp"

#include <functional>

namespace ember
{
class EditorNewProjectPanel
{
public:
    void Draw(EditorContext& context, char (&projectName)[128],
        char (&projectDirectory)[1024], ProjectTemplateId& selectedTemplate,
        bool sceneDirty, bool scriptDirty,
        const std::function<void(const ProjectTemplateResult&)>& onProjectCreated);
};
} // namespace ember
