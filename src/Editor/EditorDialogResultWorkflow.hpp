#pragma once

#include "Editor/EditorDialogResultQueue.hpp"
#include "Editor/EditorTheme.hpp"
#include "Engine/Core/Logger.hpp"

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>

namespace ember
{
struct EditorDialogResultWorkflowContext
{
    Logger& logger;
    std::function<void(const std::string&)> setStatusMessage;
    std::function<void(const std::filesystem::path&)> openProject;
    EditorThemeKind& themeKind;
    std::optional<EditorThemePalette>& customThemePalette;
    std::string& customThemeName;
    std::filesystem::path& preferencesFilePath;
    std::function<EditorThemePalette()> getActiveThemePalette;
    std::string& studioBrandingName;
    EditorThemeKind& studioBrandingTheme;
    std::array<float, 4>& studioBrandingAccent;
};

// Applies queued file-dialog results on the Editor main thread.
class EditorDialogResultWorkflow
{
public:
    [[nodiscard]] static std::size_t Process(
        EditorDialogResultQueue& queue,
        const EditorDialogResultWorkflowContext& context);
};
} // namespace ember
