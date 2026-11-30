#include "Editor/EditorThemePreferences.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace
{
int g_failures = 0;

void Check(bool condition, const char* description)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << description << '\n';
        ++g_failures;
    }
    else
    {
        std::cout << "[PASS] " << description << '\n';
    }
}
}

int main()
{
    const auto root = std::filesystem::temp_directory_path() /
        "ember_editor_theme_preferences_tests";
    std::error_code filesystemError;
    std::filesystem::remove_all(root, filesystemError);
    std::filesystem::create_directories(root, filesystemError);
    const auto path = root / "editor-preferences.json";
    std::string error;

    Check(ember::EditorThemePreferencesStore::Save(
        path, ember::EditorThemeKind::Light, &error),
        "Light theme preference can be saved");
    Check(error.empty(), "Successful save clears the error");
    auto loaded = ember::EditorThemePreferencesStore::Load(path, &error);
    Check(loaded == ember::EditorThemeKind::Light,
        "Light theme preference survives restart round-trip");

    Check(ember::EditorThemePreferencesStore::Save(
        path, ember::EditorThemeKind::Dark, &error),
        "Dark theme preference can replace the previous value");
    loaded = ember::EditorThemePreferencesStore::Load(path, &error);
    Check(loaded == ember::EditorThemeKind::Dark,
        "Dark theme preference survives restart round-trip");

    Check(ember::EditorThemePreferencesStore::Save(
        path, ember::EditorThemeKind::Custom, &error),
        "Custom theme selection can be saved");
    loaded = ember::EditorThemePreferencesStore::Load(path, &error);
    Check(loaded == ember::EditorThemeKind::Custom,
        "Custom theme selection survives restart round-trip");

    std::ofstream(path, std::ios::trunc)
        << R"({"schema_version":99,"theme":"light"})";
    Check(!ember::EditorThemePreferencesStore::Load(path, &error).has_value(),
        "Unsupported preference schema is rejected");

    std::ofstream(path, std::ios::trunc)
        << R"({"schema_version":1,"theme":"neon"})";
    Check(!ember::EditorThemePreferencesStore::Load(path, &error).has_value(),
        "Unknown theme values are rejected");

    std::ofstream(path, std::ios::trunc) << "{ invalid";
    Check(!ember::EditorThemePreferencesStore::Load(path, &error).has_value(),
        "Malformed preference JSON is rejected");

    Check(!ember::EditorThemePreferencesStore::Save(
        {}, ember::EditorThemeKind::Dark, &error),
        "Empty preference paths are rejected");

    std::filesystem::remove_all(root, filesystemError);
    if (g_failures != 0)
    {
        std::cerr << g_failures << " Editor theme preference test(s) failed.\n";
        return 1;
    }
    std::cout << "All Editor theme preference tests passed.\n";
    return 0;
}
