#include "Editor/EditorStartupSceneWorkflow.hpp"

#include "Editor/EditorStartupSceneService.hpp"
#include "Engine/Project/ProjectConfiguration.hpp"
#include "Engine/Project/ProjectConfigurationStore.hpp"
#include "Engine/Scene/ComponentRegistry.hpp"

#include <utility>

namespace ember
{
EditorStartupSceneWorkflowResult EditorStartupSceneWorkflow::Load(
    const std::filesystem::path& projectFilePath,
    const ProjectConfiguration& configuration,
    const ComponentRegistry& componentRegistry)
{
    EditorStartupSceneWorkflowResult result;
    if (configuration.startupScene.empty())
    {
        result.status = EditorStartupSceneWorkflowResult::Status::NoStartupScene;
        return result;
    }

    result.resolvedPath = ProjectConfigurationStore::ResolveStartupScene(
        projectFilePath, configuration);
    if (!result.resolvedPath)
    {
        result.status = EditorStartupSceneWorkflowResult::Status::InvalidPath;
        result.error = "Startup scene path is not a safe project-relative path";
        result.statusMessage = result.error;
        return result;
    }

    auto loaded = EditorStartupSceneService::Load(*result.resolvedPath, componentRegistry);
    result.error = std::move(loaded.error);
    switch (loaded.status)
    {
    case EditorStartupSceneLoadResult::Status::Loaded:
        result.status = EditorStartupSceneWorkflowResult::Status::Loaded;
        result.scene = std::move(loaded.scene);
        result.statusMessage = "Startup scene loaded: " + result.resolvedPath->string();
        break;
    case EditorStartupSceneLoadResult::Status::NotFound:
        result.status = EditorStartupSceneWorkflowResult::Status::NotFound;
        result.statusMessage = "Startup scene not found: " + result.resolvedPath->string();
        break;
    case EditorStartupSceneLoadResult::Status::Failed:
        result.status = EditorStartupSceneWorkflowResult::Status::Failed;
        result.statusMessage = "Startup scene load failed: " + result.error;
        break;
    }
    return result;
}
} // namespace ember
