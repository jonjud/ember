#pragma once

#include "Editor/EditorTheme.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace ember
{
struct EditorThemeFile
{
    std::string name;
    EditorThemePalette palette;
};

class EditorThemeFileStore
{
public:
    [[nodiscard]] static bool Save(const std::filesystem::path& path,
        std::string_view name, const EditorThemePalette& palette,
        std::string* error = nullptr);
    [[nodiscard]] static std::optional<EditorThemeFile> Load(
        const std::filesystem::path& path, std::string* error = nullptr);
};
} // namespace ember
