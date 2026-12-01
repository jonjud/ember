#pragma once

#include "Editor/EditorContext.hpp"

#include <filesystem>
#include <string>

namespace ember
{
class EditorExportWindowsPanel
{
public:
    void Draw(EditorContext& context, const std::filesystem::path& projectFilePath,
        std::string& outputDirectory, bool sceneDirty, bool projectLoadFailed);
};
} // namespace ember
