#pragma once

#include "Editor/EditorTheme.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace ember
{
struct EditorStudioBranding
{
    std::string brandName;
    EditorThemeKind defaultTheme = EditorThemeKind::Dark;
    EditorColor accentColor{};
};

class EditorStudioBrandingStore
{
public:
    [[nodiscard]] static bool Validate(const EditorStudioBranding& branding,
        std::string* error = nullptr);
    [[nodiscard]] static bool Save(const std::filesystem::path& path,
        const EditorStudioBranding& branding, std::string* error = nullptr);
    [[nodiscard]] static std::optional<EditorStudioBranding> Load(
        const std::filesystem::path& path, std::string* error = nullptr);
};
} // namespace ember
