#pragma once

#include "Engine/Platform/InputMap.hpp"
#include "Engine/Project/ProjectConfiguration.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace ember
{
struct EditorInputSettings
{
    InputMap inputMap;
    std::vector<std::string> customActions;
};

class EditorProjectSettingsAdapter
{
public:
    [[nodiscard]] static EditorInputSettings CreateInputSettings(
        const ProjectConfiguration& configuration);

    static void StoreInputSettings(ProjectConfiguration& configuration,
        const InputMap& inputMap, const std::vector<std::string>& customActions);

    // Builds and validates a draft without mutating the active configuration.
    [[nodiscard]] static std::optional<ProjectConfiguration> BuildCandidate(
        const ProjectConfiguration& current, const std::string& name,
        const std::filesystem::path& assetDirectory,
        const std::filesystem::path& startupScene,
        const std::filesystem::path& clangdExecutablePath,
        const std::filesystem::path& compilationDatabasePath,
        const std::filesystem::path& projectFilePath,
        std::string* error = nullptr);
};
} // namespace ember
