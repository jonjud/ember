#include "Editor/EditorProjectSettingsWorkflow.hpp"

#include "Engine/Project/ProjectConfigurationStore.hpp"

#include <system_error>
#include <utility>

namespace ember
{
EditorProjectSettingsLoadResult EditorProjectSettingsWorkflow::Load(
    const std::filesystem::path& projectFilePath)
{
    EditorProjectSettingsLoadResult result;
    auto loaded = ProjectConfigurationStore::Load(projectFilePath, &result.error);
    if (!loaded)
    {
        std::error_code existsError;
        const bool projectExists = std::filesystem::exists(projectFilePath, existsError);
        if (projectExists || existsError)
            return result;

        result.projectFileMissing = true;
        result.configuration = ProjectConfiguration{};
    }
    else
    {
        result.configuration = std::move(*loaded);
    }

    result.inputSettings =
        EditorProjectSettingsAdapter::CreateInputSettings(result.configuration);
    result.resolvedAssetDirectory = ProjectConfigurationStore::ResolveAssetDirectory(
        projectFilePath, result.configuration);
    result.succeeded = true;
    result.error.clear();
    return result;
}

bool EditorProjectSettingsWorkflow::SaveInputSettings(
    const std::filesystem::path& projectFilePath,
    ProjectConfiguration& configuration,
    const InputMap& inputMap,
    const std::vector<std::string>& customActions,
    std::string* error)
{
    EditorProjectSettingsAdapter::StoreInputSettings(
        configuration, inputMap, customActions);
    return ProjectConfigurationStore::Save(projectFilePath, configuration, error);
}

EditorProjectSettingsSaveResult EditorProjectSettingsWorkflow::SaveProjectSettings(
    const std::filesystem::path& projectFilePath,
    const ProjectConfiguration& current,
    const std::string& name,
    const std::filesystem::path& assetDirectory,
    const std::filesystem::path& startupScene,
    const std::filesystem::path& clangdExecutablePath,
    const std::filesystem::path& compilationDatabasePath,
    const InputMap& inputMap,
    const std::vector<std::string>& customActions)
{
    EditorProjectSettingsSaveResult result;
    auto candidate = EditorProjectSettingsAdapter::BuildCandidate(
        current, name, assetDirectory, startupScene, clangdExecutablePath,
        compilationDatabasePath, projectFilePath, &result.error);
    if (!candidate)
        return result;

    const auto resolvedAssetDirectory =
        ProjectConfigurationStore::ResolveAssetDirectory(projectFilePath, *candidate);
    if (!resolvedAssetDirectory)
    {
        result.error = "Asset directory could not be resolved after validation.";
        return result;
    }

    EditorProjectSettingsAdapter::StoreInputSettings(
        *candidate, inputMap, customActions);
    if (!ProjectConfigurationStore::Save(projectFilePath, *candidate, &result.error))
        return result;

    result.configuration = std::move(*candidate);
    result.resolvedAssetDirectory = *resolvedAssetDirectory;
    result.succeeded = true;
    return result;
}
} // namespace ember
