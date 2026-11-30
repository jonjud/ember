#pragma once

#include "Editor/EditorContext.hpp"

#include <filesystem>

namespace ember
{
class EditorExportWindowsPanel
{
public:
    void Draw(EditorContext& context, const std::filesystem::path& projectFilePath,
        char (&outputDirectory)[1024], bool sceneDirty, bool projectLoadFailed);
};
} // namespace ember
