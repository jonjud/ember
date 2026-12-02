#include "Editor/EditorSceneFileService.hpp"

#include "Engine/Project/ProjectConfigurationStore.hpp"
#include "Engine/Scene/ComponentRegistry.hpp"
#include "Engine/Scene/SceneSerializer.hpp"

namespace ember
{
std::optional<std::filesystem::path> EditorSceneFileService::ResolvePath(
    const std::filesystem::path& projectFilePath,
    const ProjectConfiguration& projectConfiguration,
    const std::filesystem::path& scenePath)
{
    ProjectConfiguration candidate = projectConfiguration;
    candidate.startupScene = scenePath;
    return ProjectConfigurationStore::ResolveStartupScene(
        projectFilePath, candidate);
}

bool EditorSceneFileService::Save(const Scene& scene,
    const std::filesystem::path& resolvedPath,
    const ComponentRegistry& registry, std::string& error)
{
    return SceneSerializer::Save(scene, resolvedPath, &error, &registry);
}

std::optional<Scene> EditorSceneFileService::Load(
    const std::filesystem::path& resolvedPath,
    const ComponentRegistry& registry, std::string& error)
{
    Scene scene;
    if (!SceneSerializer::Load(scene, resolvedPath, &error, &registry))
        return std::nullopt;
    return scene;
}
} // namespace ember
