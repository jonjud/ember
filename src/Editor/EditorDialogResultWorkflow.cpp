#include "Editor/EditorDialogResultWorkflow.hpp"

#include "Editor/EditorDialogFileActions.hpp"
#include "Editor/EditorDialogResultProcessor.hpp"
#include "Editor/EditorStudioBranding.hpp"
#include "Engine/Core/FileSystem.hpp"

namespace ember
{
std::size_t EditorDialogResultWorkflow::Process(
    EditorDialogResultQueue& queue,
    const EditorDialogResultWorkflowContext& context)
{
    EditorDialogResultHandlers handlers;
    handlers.onCancelled = [&context](EditorDialogRequestType type)
    {
        const char* message = "File dialog cancelled";
        switch (type)
        {
        case EditorDialogRequestType::OpenProject: message = "Open Project cancelled"; break;
        case EditorDialogRequestType::ImportTheme: message = "Import Theme cancelled"; break;
        case EditorDialogRequestType::ExportTheme: message = "Export Theme cancelled"; break;
        case EditorDialogRequestType::ExportStudioBranding: message = "Studio branding export cancelled"; break;
        }
        context.setStatusMessage(message);
    };
    handlers.onOpenProject = [&context](const std::filesystem::path& path)
    {
        context.openProject(path);
    };
    handlers.onImportTheme = [&context](const std::filesystem::path& selectedPath)
    {
        const auto result = EditorDialogFileActions::ImportTheme(selectedPath);
        if (!result.succeeded || !result.theme)
        {
            context.setStatusMessage("Import Theme failed: " + result.error.substr(0, 180));
            context.logger.Warning("Appearance", "Could not import theme: " + result.error);
            return;
        }

        const EditorThemeFile& theme = *result.theme;
        context.themeKind = EditorThemeKind::Custom;
        context.customThemePalette = theme.palette;
        context.customThemeName = theme.name;
        if (!context.preferencesFilePath.empty())
        {
            const auto persistence = EditorDialogFileActions::PersistImportedTheme(
                context.preferencesFilePath, theme);
            if (!persistence.succeeded)
            {
                const std::string warning = persistence.themeFileSaved
                    ? "Custom theme is active for this session but its preference could not be saved: "
                    : "Custom theme is active for this session but could not be stored: ";
                context.logger.Warning("Appearance", warning + persistence.error);
            }
        }
        else
        {
            context.logger.Warning("Appearance",
                "Custom theme is active for this session only because the preferences directory is unavailable");
        }
        context.setStatusMessage("Imported theme: " + theme.name.substr(0, 200));
        context.logger.Info("Appearance", "Imported theme: " + theme.name);
    };
    handlers.onExportTheme = [&context](const std::filesystem::path& selectedPath)
    {
        const std::string name = context.customThemeName.empty()
            ? "EMBER Theme" : context.customThemeName;
        const auto result = EditorDialogFileActions::ExportTheme(
            selectedPath, name, context.getActiveThemePalette());
        if (!result.succeeded)
        {
            context.setStatusMessage("Export Theme failed: " + result.error.substr(0, 180));
            context.logger.Warning("Appearance", "Could not export theme: " + result.error);
            return;
        }
        context.setStatusMessage("Exported theme: " + PathToUtf8(result.path).substr(0, 200));
        context.logger.Info("Appearance", "Exported theme: " + PathToUtf8(result.path));
    };
    handlers.onExportStudioBranding = [&context](const std::filesystem::path& selectedPath)
    {
        EditorStudioBranding branding;
        branding.brandName = context.studioBrandingName;
        branding.defaultTheme = context.studioBrandingTheme;
        branding.accentColor = {context.studioBrandingAccent[0], context.studioBrandingAccent[1],
            context.studioBrandingAccent[2], context.studioBrandingAccent[3]};
        const auto result = EditorDialogFileActions::ExportStudioBranding(
            selectedPath, branding);
        if (!result.succeeded)
        {
            context.setStatusMessage("Studio branding save failed: " + result.error.substr(0, 180));
            context.logger.Warning("Appearance", "Could not save studio branding: " + result.error);
            return;
        }
        context.setStatusMessage("Saved studio branding: " + PathToUtf8(result.path).substr(0, 190));
        context.logger.Info("Appearance", "Saved studio branding: " + PathToUtf8(result.path));
    };

    return EditorDialogResultProcessor::Process(queue, handlers);
}
} // namespace ember
