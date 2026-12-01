#include "Editor/EditorDialogResultProcessor.hpp"

namespace ember
{
std::size_t EditorDialogResultProcessor::Process(
    EditorDialogResultQueue& queue, const EditorDialogResultHandlers& handlers)
{
    const auto pending = queue.Drain();
    for (const EditorPendingDialogResult& result : pending)
    {
        if (result.cancelled)
        {
            if (handlers.onCancelled) handlers.onCancelled(result.type);
            continue;
        }

        const std::filesystem::path selectedPath =
            std::filesystem::u8path(result.pathUtf8.begin(), result.pathUtf8.end());
        switch (result.type)
        {
        case EditorDialogRequestType::OpenProject:
            if (handlers.onOpenProject) handlers.onOpenProject(selectedPath);
            break;
        case EditorDialogRequestType::ImportTheme:
            if (handlers.onImportTheme) handlers.onImportTheme(selectedPath);
            break;
        case EditorDialogRequestType::ExportTheme:
            if (handlers.onExportTheme) handlers.onExportTheme(selectedPath);
            break;
        case EditorDialogRequestType::ExportStudioBranding:
            if (handlers.onExportStudioBranding) handlers.onExportStudioBranding(selectedPath);
            break;
        }
    }
    return pending.size();
}
} // namespace ember
