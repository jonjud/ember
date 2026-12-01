#pragma once

#include "Engine/Core/Logger.hpp"
#include "Editor/EditorTheme.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace ember
{
[[nodiscard]] bool ConfigureEditorUserState(
    Logger& editorLogger,
    Logger& runtimeLogger,
    EditorThemeKind& themeKind,
    std::optional<EditorThemePalette>& customThemePalette,
    std::string& customThemeName,
    std::filesystem::path& preferencesFilePath,
    bool& hasUserThemePreference);
} // namespace ember
