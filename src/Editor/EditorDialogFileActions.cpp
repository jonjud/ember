#include "Editor/EditorDialogFileActions.hpp"

#include "Editor/EditorThemePreferences.hpp"

namespace ember
{
namespace
{
std::filesystem::path WithExtension(
    const std::filesystem::path& path, const char* extension)
{
    std::filesystem::path result = path;
    if (result.extension() != extension) result += extension;
    return result;
}
}

EditorDialogFileActionResult EditorDialogFileActions::ImportTheme(
    const std::filesystem::path& path)
{
    EditorDialogFileActionResult result;
    result.path = path;
    result.theme = EditorThemeFileStore::Load(path, &result.error);
    result.succeeded = result.theme.has_value();
    return result;
}

EditorDialogFileActionResult EditorDialogFileActions::PersistImportedTheme(
    const std::filesystem::path& preferencesPath, const EditorThemeFile& theme)
{
    EditorDialogFileActionResult result;
    if (preferencesPath.empty())
    {
        result.error = "Theme preferences path is empty.";
        return result;
    }

    result.path = preferencesPath.parent_path() / "custom-theme.embertheme";
    if (!EditorThemeFileStore::Save(result.path, theme.name, theme.palette, &result.error))
        return result;

    result.themeFileSaved = true;
    result.succeeded = EditorThemePreferencesStore::Save(
        preferencesPath, EditorThemeKind::Custom, &result.error);
    return result;
}

EditorDialogFileActionResult EditorDialogFileActions::ExportTheme(
    const std::filesystem::path& path, const std::string& name,
    const EditorThemePalette& palette)
{
    EditorDialogFileActionResult result;
    result.path = WithExtension(path, ".embertheme");
    result.succeeded = EditorThemeFileStore::Save(
        result.path, name, palette, &result.error);
    return result;
}

EditorDialogFileActionResult EditorDialogFileActions::ExportStudioBranding(
    const std::filesystem::path& path, const EditorStudioBranding& branding)
{
    EditorDialogFileActionResult result;
    result.path = WithExtension(path, ".json");
    result.succeeded = EditorStudioBrandingStore::Save(
        result.path, branding, &result.error);
    return result;
}
} // namespace ember
