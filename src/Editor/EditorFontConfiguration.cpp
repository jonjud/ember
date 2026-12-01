#include "Editor/EditorFontConfiguration.hpp"

#include "Engine/Core/FileSystem.hpp"
#include "Engine/Core/Logger.hpp"

#include <SDL3/SDL.h>
#include <imgui.h>

#include <filesystem>
#include <string>

namespace ember
{
void ConfigureEditorFonts(float dpiScale, Logger& logger)
{
    ImGuiIO& imguiIO = ImGui::GetIO();
    const char* fontBasePath = SDL_GetBasePath();
    if (fontBasePath == nullptr)
    {
        logger.Warning("Editor",
            "Could not resolve Editor executable path for bundled fonts");
        return;
    }

    const std::filesystem::path thaiFontPath =
        std::filesystem::u8path(fontBasePath) / "fonts" / "NotoSansThai-VF.ttf";
    const std::string thaiFontPathUtf8 = PathToUtf8(thaiFontPath);
    ImFont* thaiFont = imguiIO.Fonts->AddFontFromFileTTF(
        thaiFontPathUtf8.c_str(), 16.0F * dpiScale, nullptr,
        imguiIO.Fonts->GetGlyphRangesThai());
    if (thaiFont != nullptr)
    {
        imguiIO.FontDefault = thaiFont;
        return;
    }

    logger.Warning("Editor",
        "Could not load bundled Noto Sans Thai font; using ImGui default font");
}
} // namespace ember
