#pragma once

#include "Editor/EditorStudioBranding.hpp"
#include "Editor/EditorThemeFile.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace ember
{
struct EditorDialogFileActionResult
{
    bool succeeded = false;
    bool themeFileSaved = false;
    std::filesystem::path path;
    std::optional<EditorThemeFile> theme;
    std::string error;
};

// Performs theme and Studio Branding file actions without owning Editor state.
class EditorDialogFileActions
{
public:
    [[nodiscard]] static EditorDialogFileActionResult ImportTheme(
        const std::filesystem::path& path);
    [[nodiscard]] static EditorDialogFileActionResult PersistImportedTheme(
        const std::filesystem::path& preferencesPath, const EditorThemeFile& theme);
    [[nodiscard]] static EditorDialogFileActionResult ExportTheme(
        const std::filesystem::path& path, const std::string& name,
        const EditorThemePalette& palette);
    [[nodiscard]] static EditorDialogFileActionResult ExportStudioBranding(
        const std::filesystem::path& path, const EditorStudioBranding& branding);
};
} // namespace ember
