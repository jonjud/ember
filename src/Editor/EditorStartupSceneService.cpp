#include "Editor/EditorStartupSceneService.hpp"

#include "Engine/Scene/ComponentRegistry.hpp"
#include "Engine/Scene/SceneSerializer.hpp"

#include <system_error>
#include <utility>

namespace ember
{
EditorStartupSceneLoadResult EditorStartupSceneService::Load(
    const std::filesystem::path& path,
    const ComponentRegistry& componentRegistry)
{
    EditorStartupSceneLoadResult result;
    if (path.empty())
    {
        result.error = "Startup scene path is empty";
        return result;
    }

    std::error_code filesystemError;
    const bool exists = std::filesystem::exists(path, filesystemError);
    if (filesystemError)
    {
        result.error = "Could not inspect startup scene: " + filesystemError.message();
        return result;
    }
    if (!exists)
    {
        result.status = EditorStartupSceneLoadResult::Status::NotFound;
        result.error = "Startup scene file does not exist";
        return result;
    }

    Scene loadedScene;
    if (!SceneSerializer::Load(loadedScene, path, &result.error, &componentRegistry))
    {
        result.status = EditorStartupSceneLoadResult::Status::Failed;
        return result;
    }

    result.status = EditorStartupSceneLoadResult::Status::Loaded;
    result.scene.emplace(std::move(loadedScene));
    return result;
}
} // namespace ember
