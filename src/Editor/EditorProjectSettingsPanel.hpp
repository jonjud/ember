#pragma once

#include "Editor/EditorContext.hpp"
#include "Editor/ClangdSession.hpp"

#include <filesystem>
#include <functional>
#include <memory>
#include <string>

namespace ember
{
class EditorProjectSettingsPanel
{
public:
    void Draw(EditorContext& context, const std::filesystem::path& projectFilePath,
        std::string& projectName, std::string& assetDirectory,
        std::string& startupScenePath, std::string& clangdPath,
        std::string& compilationDatabasePath, std::string& compilationDatabaseStatus,
        std::unique_ptr<ClangdSession>& clangdSession, std::string& clangdSessionStatus,
        const std::function<bool()>& saveProjectSettings);
};
} // namespace ember
