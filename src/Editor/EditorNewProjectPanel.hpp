#pragma once

#include "Editor/EditorContext.hpp"
#include "Engine/Project/ProjectTemplateService.hpp"

#include <functional>
#include <string>

namespace ember
{
class EditorNewProjectPanel
{
public:
    void Draw(EditorContext& context, std::string& projectName,
        std::string& projectDirectory, ProjectTemplateId& selectedTemplate,
        bool sceneDirty, bool scriptDirty,
        const std::function<void(const ProjectTemplateResult&)>& onProjectCreated);
};
} // namespace ember
