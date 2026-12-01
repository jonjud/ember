#include "Editor/EditorStartupConfiguration.hpp"

#include "Editor/EditorThemeFile.hpp"
#include "Editor/EditorThemePreferences.hpp"

#include <SDL3/SDL.h>

#include <memory>
#include <system_error>
#include <utility>

namespace ember
{
bool ConfigureEditorUserState(
    Logger& editorLogger,
    Logger& runtimeLogger,
    EditorThemeKind& themeKind,
    std::optional<EditorThemePalette>& customThemePalette,
    std::string& customThemeName,
    std::filesystem::path& preferencesFilePath,
    bool& hasUserThemePreference)
{
    char* preferencePath = SDL_GetPrefPath("EMBER", "EMBER");
    if (preferencePath == nullptr)
    {
        editorLogger.Warning("Logging",
            "Could not resolve the per-user log directory; console logging remains active");
        return false;
    }

    const std::filesystem::path preferenceDirectory =
        std::filesystem::u8path(preferencePath);
    preferencesFilePath = preferenceDirectory / "editor-preferences.json";
    SDL_free(preferencePath);

    std::error_code preferenceFileError;
    if (std::filesystem::exists(preferencesFilePath, preferenceFileError))
    {
        std::string preferenceError;
        const auto savedTheme = EditorThemePreferencesStore::Load(
            preferencesFilePath, &preferenceError);
        if (savedTheme && *savedTheme != EditorThemeKind::Custom)
        {
            themeKind = *savedTheme;
            hasUserThemePreference = true;
        }
        else if (savedTheme == EditorThemeKind::Custom)
        {
            const auto customTheme = EditorThemeFileStore::Load(
                preferenceDirectory / "custom-theme.embertheme",
                &preferenceError);
            if (customTheme)
            {
                themeKind = EditorThemeKind::Custom;
                hasUserThemePreference = true;
                customThemePalette = customTheme->palette;
                customThemeName = customTheme->name;
                editorLogger.Info("Appearance",
                    "Restored custom theme: " + customTheme->name);
            }
            else
            {
                themeKind = EditorThemeKind::Dark;
                editorLogger.Warning("Appearance",
                    "Could not restore custom theme; using Dark theme: " +
                    preferenceError);
                std::string saveError;
                if (!EditorThemePreferencesStore::Save(
                        preferencesFilePath, themeKind, &saveError))
                    editorLogger.Warning("Appearance",
                        "Could not reset missing custom theme preference: " +
                        saveError);
            }
        }
        else
        {
            themeKind = EditorThemeKind::Dark;
            editorLogger.Warning("Appearance",
                "Could not load Editor theme preference; using Dark theme: " +
                preferenceError);
        }
    }

    const std::filesystem::path logDirectory = preferenceDirectory / "logs";
    std::error_code logDirectoryError;
    std::filesystem::create_directories(logDirectory, logDirectoryError);
    if (!logDirectoryError)
    {
        auto editorFileSink = std::make_shared<FileLogSink>(
            logDirectory / "ember-editor.log");
        if (editorFileSink->IsOpen())
            editorLogger.AddSink(std::move(editorFileSink));
        else
            editorLogger.Warning("Logging",
                "Could not open the Editor log file; console logging remains active");

        auto runtimeFileSink = std::make_shared<FileLogSink>(
            logDirectory / "ember-runtime.log");
        if (runtimeFileSink->IsOpen())
            runtimeLogger.AddSink(std::move(runtimeFileSink));
        else
            editorLogger.Warning("Logging",
                "Could not open the game-runtime log file");
    }
    else
    {
        editorLogger.Warning("Logging",
            "Could not create the per-user log directory; console logging remains active");
    }

    return true;
}
} // namespace ember
