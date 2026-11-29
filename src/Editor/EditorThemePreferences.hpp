#pragma once

#include "Editor/EditorTheme.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace ember
{
class EditorThemePreferencesStore
{
public:
    [[nodiscard]] static bool Save(const std::filesystem::path& path,
        EditorThemeKind kind, std::string* error = nullptr);
    [[nodiscard]] static std::optional<EditorThemeKind> Load(
        const std::filesystem::path& path, std::string* error = nullptr);
};
} // namespace ember
