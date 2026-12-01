#include "Editor/EditorContentDiscovery.hpp"

#include "Engine/Core/Logger.hpp"

#include "Editor/EditorStudioBranding.hpp"
#include "Editor/KnowledgeHub.hpp"

#include <SDL3/SDL.h>

#include <cstdlib>
#include <filesystem>
#include <system_error>
#include <vector>

namespace ember
{
void LoadEditorContentConfiguration(
    Logger& logger,
    KnowledgeHub& knowledgeHub,
    std::string& documentationError,
    std::string& studioBrandName,
    std::optional<EditorColor>& studioAccentColor,
    EditorThemeKind& themeKind,
    bool hasUserThemePreference)
{
    char* executableDirectory = SDL_GetBasePath();
    if (executableDirectory == nullptr)
        return;

    const std::filesystem::path executablePath =
        std::filesystem::u8path(executableDirectory);
    SDL_free(executableDirectory);

    std::vector<std::filesystem::path> documentationRoots;
    if (const char* overridePath = std::getenv("EMBER_DOCUMENTATION_PATH");
        overridePath != nullptr && overridePath[0] != 0)
        documentationRoots.push_back(std::filesystem::u8path(overridePath));
    documentationRoots.push_back(executablePath / "documentation");
    documentationRoots.push_back(std::filesystem::current_path() / "docs");

    if (!knowledgeHub.LoadFromCandidates(
        documentationRoots, EMBER_ENGINE_VERSION))
    {
        documentationError = knowledgeHub.GetError();
        logger.Warning("Documentation", documentationError);
    }
    else
    {
        if (!knowledgeHub.GetVersionWarning().empty())
            logger.Warning("Documentation", knowledgeHub.GetVersionWarning());
        logger.Info("Documentation", "Loaded documentation from " +
            knowledgeHub.GetRoot().string() + " for EMBER " +
            knowledgeHub.GetEngineVersion());
    }

    const std::filesystem::path brandingPath =
        executablePath / "ember-studio.json";
    std::error_code brandingFileError;
    if (!std::filesystem::exists(brandingPath, brandingFileError))
        return;

    std::string brandingError;
    const auto branding = EditorStudioBrandingStore::Load(
        brandingPath, &brandingError);
    if (!branding)
    {
        logger.Warning("Appearance",
            "Ignored invalid studio branding: " + brandingError);
        return;
    }

    studioBrandName = branding->brandName;
    studioAccentColor = branding->accentColor;
    if (!hasUserThemePreference)
        themeKind = branding->defaultTheme;
    logger.Info("Appearance",
        "Loaded studio branding: " + branding->brandName);
}
} // namespace ember
