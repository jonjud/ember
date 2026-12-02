#pragma once

#include "Editor/EditorProjectSettingsAdapter.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace ember
{
struct EditorProjectSettingsLoadResult
{
    bool succeeded = false;
    bool projectFileMissing = false;
    ProjectConfiguration configuration;
    EditorInputSettings inputSettings;
    std::optional<std::filesystem::path> resolvedAssetDirectory;
    std::string error;
};

struct EditorProjectSettingsSaveResult
{
    bool succeeded = false;
    ProjectConfiguration configuration;
    std::filesystem::path resolvedAssetDirectory;
    std::string error;
};

class EditorProjectSettingsWorkflow
{
public:
    [[nodiscard]] static EditorProjectSettingsLoadResult Load(
        const std::filesystem::path& projectFilePath);

    [[nodiscard]] static bool SaveInputSettings(
        const std::filesystem::path& projectFilePath,
        ProjectConfiguration& configuration,
        const InputMap& inputMap,
        const std::vector<std::string>& customActions,
        std::string* error = nullptr);

    [[nodiscard]] static EditorProjectSettingsSaveResult SaveProjectSettings(
        const std::filesystem::path& projectFilePath,
        const ProjectConfiguration& current,
        const std::string& name,
        const std::filesystem::path& assetDirectory,
        const std::filesystem::path& startupScene,
        const std::filesystem::path& clangdExecutablePath,
        const std::filesystem::path& compilationDatabasePath,
        const InputMap& inputMap,
        const std::vector<std::string>& customActions);
};
} // namespace ember
