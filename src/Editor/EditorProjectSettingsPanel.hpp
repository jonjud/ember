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
        char (&projectName)[128], char (&assetDirectory)[260],
        char (&startupScenePath)[260], char (&clangdPath)[1024],
        char (&compilationDatabasePath)[260], std::string& compilationDatabaseStatus,
        std::unique_ptr<ClangdSession>& clangdSession, std::string& clangdSessionStatus,
        const std::function<bool()>& saveProjectSettings);
};
} // namespace ember
