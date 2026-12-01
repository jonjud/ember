#pragma once

#include "Editor/EditorDialogResultQueue.hpp"

#include <cstddef>
#include <filesystem>
#include <functional>

namespace ember
{
struct EditorDialogResultHandlers
{
    std::function<void(EditorDialogRequestType)> onCancelled;
    std::function<void(const std::filesystem::path&)> onOpenProject;
    std::function<void(const std::filesystem::path&)> onImportTheme;
    std::function<void(const std::filesystem::path&)> onExportTheme;
    std::function<void(const std::filesystem::path&)> onExportStudioBranding;
};

// Drains asynchronous dialog results and dispatches them on the caller's thread.
// Handlers are responsible for Editor state changes; this processor owns no Editor state.
class EditorDialogResultProcessor
{
public:
    [[nodiscard]] static std::size_t Process(
        EditorDialogResultQueue& queue, const EditorDialogResultHandlers& handlers);
};
} // namespace ember
