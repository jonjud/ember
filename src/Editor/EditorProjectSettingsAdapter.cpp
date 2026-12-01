#include "Editor/EditorProjectSettingsAdapter.hpp"

#include "Engine/Project/ProjectConfigurationStore.hpp"

namespace ember
{
EditorInputSettings EditorProjectSettingsAdapter::CreateInputSettings(
    const ProjectConfiguration& configuration)
{
    EditorInputSettings result;
    if (!configuration.inputBindingsConfigured)
    {
        result.inputMap = InputMap::CreateDefaultMovementMap();
        return result;
    }

    for (const auto& [action, keys] : configuration.inputBindings)
    {
        if (keys.empty())
        {
            (void)result.inputMap.CreateAction(action);
        }
        for (const std::int32_t key : keys)
        {
            // Validate persisted integers before converting them to SDL's enum.
            // BindAction rejects UNKNOWN but intentionally accepts enum values,
            // so the adapter must also enforce SDL's declared scancode range.
            if (key <= static_cast<std::int32_t>(SDL_SCANCODE_UNKNOWN) ||
                key >= static_cast<std::int32_t>(SDL_SCANCODE_COUNT))
            {
                continue;
            }
            (void)result.inputMap.BindAction(action, static_cast<SDL_Scancode>(key));
        }
    }

    for (const auto& [action, keys] : configuration.inputBindings)
    {
        (void)keys;
        if (action != "MoveLeft" && action != "MoveRight" &&
            action != "MoveUp" && action != "MoveDown")
        {
            result.customActions.push_back(action);
        }
    }
    return result;
}

void EditorProjectSettingsAdapter::StoreInputSettings(
    ProjectConfiguration& configuration, const InputMap& inputMap,
    const std::vector<std::string>& customActions)
{
    configuration.inputBindings.clear();
    configuration.inputBindingsConfigured = true;
    for (const auto& [action, keys] : inputMap.GetAllBindings())
    {
        auto& storedKeys = configuration.inputBindings[action];
        for (const SDL_Scancode key : keys)
            storedKeys.push_back(static_cast<std::int32_t>(key));
    }
    for (const std::string& action : customActions)
        configuration.inputBindings.try_emplace(action);
}

std::optional<ProjectConfiguration> EditorProjectSettingsAdapter::BuildCandidate(
    const ProjectConfiguration& current, const std::string& name,
    const std::filesystem::path& assetDirectory,
    const std::filesystem::path& startupScene,
    const std::filesystem::path& clangdExecutablePath,
    const std::filesystem::path& compilationDatabasePath,
    const std::filesystem::path& projectFilePath, std::string* error)
{
    const auto fail = [error](const char* message)
        -> std::optional<ProjectConfiguration>
    {
        if (error != nullptr)
            *error = message;
        return std::nullopt;
    };

    if (name.empty())
        return fail("Project name must not be empty.");

    ProjectConfiguration candidate = current;
    candidate.name = name;
    candidate.assetDirectory = assetDirectory;
    candidate.startupScene = startupScene;
    candidate.clangdExecutablePath = clangdExecutablePath;
    candidate.compilationDatabasePath = compilationDatabasePath;

    if (!ProjectConfigurationStore::ResolveAssetDirectory(projectFilePath, candidate))
        return fail("Asset directory must be a safe relative path.");
    if (!startupScene.empty() &&
        !ProjectConfigurationStore::ResolveStartupScene(projectFilePath, candidate))
        return fail("Startup scene must be a safe relative path.");
    if (!compilationDatabasePath.empty() &&
        !ProjectConfigurationStore::ResolveCompilationDatabase(projectFilePath, candidate))
        return fail("Compilation database must be a safe project-relative path.");

    if (error != nullptr)
        error->clear();
    return candidate;
}
} // namespace ember
