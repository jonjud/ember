#pragma once

#include "Editor/EditorTheme.hpp"

#include <optional>
#include <string>

namespace ember
{
class Logger;
class KnowledgeHub;

void LoadEditorContentConfiguration(
    Logger& logger,
    KnowledgeHub& knowledgeHub,
    std::string& documentationError,
    std::string& studioBrandName,
    std::optional<EditorColor>& studioAccentColor,
    EditorThemeKind& themeKind,
    bool hasUserThemePreference);
} // namespace ember
