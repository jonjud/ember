#include "Editor/EditorExportWindowsPanel.hpp"

#include "Engine/Project/ProjectExporter.hpp"

#include <SDL3/SDL.h>
#include <imgui.h>

#include <cstdio>
#include <string>

namespace ember
{
namespace
{
int ResizeStringInput(ImGuiInputTextCallbackData* data)
{
    if (data->EventFlag == ImGuiInputTextFlags_CallbackResize)
    {
        auto* value = static_cast<std::string*>(data->UserData);
        value->resize(static_cast<std::size_t>(data->BufTextLen));
        data->Buf = value->data();
    }
    return 0;
}

void InputTextString(const char* label, std::string& value)
{
    ImGui::InputText(label, value.data(), value.capacity() + 1,
        ImGuiInputTextFlags_CallbackResize, ResizeStringInput, &value);
}

std::string PathToUtf8(const std::filesystem::path& path)
{
    const auto value = path.u8string();
    return std::string(value.begin(), value.end());
}
}

void EditorExportWindowsPanel::Draw(EditorContext& context,
    const std::filesystem::path& projectFilePath, std::string& outputDirectory,
    bool sceneDirty, bool projectLoadFailed)
{
    if (!ImGui::BeginPopupModal("Export Windows Game", nullptr,
        ImGuiWindowFlags_AlwaysAutoResize))
        return;

    ImGui::TextWrapped("Create a standalone Windows game folder containing the EMBER runtime, project and assets.");
    ImGui::Spacing();
    ImGui::Text("Output directory");
    ImGui::SetNextItemWidth(520.0F);
    InputTextString("##ExportOutputDirectory", outputDirectory);
    ImGui::TextDisabled("Choose a new or empty folder outside the source project.");

    if (sceneDirty)
    {
        const EditorColor& warning = context.themePalette.warning;
        ImGui::TextColored(ImVec4(warning.r, warning.g, warning.b, warning.a),
            "Save the current scene before exporting.");
    }
    if (context.isPlaying)
    {
        const EditorColor& warning = context.themePalette.warning;
        ImGui::TextColored(ImVec4(warning.r, warning.g, warning.b, warning.a),
            "Stop Play Mode before exporting.");
    }

    ImGui::Separator();
    const bool canExport = !context.isPlaying && !sceneDirty &&
        !projectLoadFailed && !outputDirectory.empty();
    ImGui::BeginDisabled(!canExport);
    if (ImGui::Button("Export", ImVec2(120.0F, 0.0F)))
    {
        const char* executableDirectory = SDL_GetBasePath();
        std::filesystem::path runtimePath;
        if (executableDirectory != nullptr)
        {
            runtimePath = std::filesystem::u8path(executableDirectory);
            runtimePath /= "ember_runtime.exe";
        }

        ProjectExportResult result;
        std::string error;
        if (runtimePath.empty() ||
            !ProjectExporter::ExportWindows(projectFilePath, runtimePath,
                std::filesystem::u8path(outputDirectory), &result, &error))
        {
            if (error.empty()) error = "Could not locate ember_runtime.exe beside the Editor.";
            std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                "Windows export failed: %.190s", error.c_str());
            context.logger.Error("Export", error);
        }
        else
        {
            const std::string exportedPath = PathToUtf8(result.outputDirectory);
            std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                "Windows game exported: %.190s", exportedPath.c_str());
            context.logger.Info("Export", "Windows game export completed: " + exportedPath);
            ImGui::CloseCurrentPopup();
        }
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120.0F, 0.0F)))
        ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}
} // namespace ember
