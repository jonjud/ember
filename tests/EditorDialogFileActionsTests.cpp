#include "Editor/EditorDialogFileActions.hpp"
#include "Editor/EditorThemePreferences.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace
{
int failures = 0;

void Check(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << message << '\n';
        ++failures;
    }
    else
    {
        std::cout << "[PASS] " << message << '\n';
    }
}
}

int main()
{
    const auto root = std::filesystem::temp_directory_path() /
        "ember_editor_dialog_file_actions_tests";
    std::error_code filesystemError;
    std::filesystem::remove_all(root, filesystemError);
    std::filesystem::create_directories(root, filesystemError);
    if (filesystemError)
    {
        std::cerr << "Could not create test directory: " << filesystemError.message() << '\n';
        return 1;
    }

    const auto palette = ember::GetEditorThemePalette(ember::EditorThemeKind::Dark);
    const auto themeExport = ember::EditorDialogFileActions::ExportTheme(
        root / "custom-theme", "Test Theme", palette);
    Check(themeExport.succeeded && themeExport.path.extension() == ".embertheme",
        "Theme export appends the expected extension");
    const auto themeImport = ember::EditorDialogFileActions::ImportTheme(themeExport.path);
    Check(themeImport.succeeded && themeImport.theme.has_value(),
        "Exported theme can be imported");
    Check(themeImport.theme && themeImport.theme->name == "Test Theme" &&
        themeImport.theme->palette.accent.r == palette.accent.r,
        "Imported theme preserves its name and palette");

    if (!themeImport.theme)
    {
        std::filesystem::remove_all(root, filesystemError);
        return 1;
    }

    const auto preferencesPath = root / "preferences" / "editor-theme.json";
    const auto persistedTheme = ember::EditorDialogFileActions::PersistImportedTheme(
        preferencesPath, *themeImport.theme);
    Check(persistedTheme.succeeded && persistedTheme.themeFileSaved,
        "Imported theme and custom theme preference are persisted");
    const auto savedPreference = ember::EditorThemePreferencesStore::Load(preferencesPath);
    Check(savedPreference && *savedPreference == ember::EditorThemeKind::Custom &&
        std::filesystem::exists(persistedTheme.path),
        "Persisted theme preference points to the saved custom theme file");

    const auto emptyPersistence = ember::EditorDialogFileActions::PersistImportedTheme(
        {}, *themeImport.theme);
    Check(!emptyPersistence.succeeded && !emptyPersistence.themeFileSaved,
        "Theme preference persistence rejects an empty preferences path");

    const auto invalidThemePath = root / "invalid.embertheme";
    { std::ofstream out(invalidThemePath, std::ios::binary); out << "invalid theme"; }
    const auto invalidTheme = ember::EditorDialogFileActions::ImportTheme(invalidThemePath);
    Check(!invalidTheme.succeeded && !invalidTheme.error.empty(),
        "Invalid theme import returns a useful error");

    const auto existingExtension = ember::EditorDialogFileActions::ExportTheme(
        root / "already-named.embertheme", "Existing Extension", palette);
    Check(existingExtension.succeeded &&
        existingExtension.path.filename() == "already-named.embertheme",
        "Theme export does not duplicate an existing extension");

    ember::EditorStudioBranding branding;
    branding.brandName = "Test Studio";
    branding.defaultTheme = ember::EditorThemeKind::Light;
    branding.accentColor = {0.2F, 0.4F, 0.6F, 1.0F};
    const auto brandingExport = ember::EditorDialogFileActions::ExportStudioBranding(
        root / "studio-branding", branding);
    Check(brandingExport.succeeded && brandingExport.path.extension() == ".json",
        "Studio branding export appends the JSON extension");
    const auto loadedBranding = ember::EditorStudioBrandingStore::Load(
        brandingExport.path);
    Check(loadedBranding && loadedBranding->brandName == branding.brandName &&
        loadedBranding->defaultTheme == branding.defaultTheme &&
        loadedBranding->accentColor.g == branding.accentColor.g,
        "Exported Studio branding preserves its settings");

    std::filesystem::remove_all(root, filesystemError);
    if (failures != 0) return 1;
    std::cout << "All dialog file action tests passed.\n";
    return 0;
}
