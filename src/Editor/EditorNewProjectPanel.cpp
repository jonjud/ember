#include "Editor/EditorNewProjectPanel.hpp"

#include "Engine/Project/ProjectTemplateService.hpp"

#include <imgui.h>

#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>

namespace ember
{
namespace
{
int ResizeStringInputCallback(ImGuiInputTextCallbackData* data)
{
    if (data->EventFlag == ImGuiInputTextFlags_CallbackResize)
    {
        auto* value = static_cast<std::string*>(data->UserData);
        value->resize(static_cast<std::size_t>(data->BufTextLen));
        data->Buf = value->data();
    }
    return 0;
}

void InputTextWithString(const char* label, std::string& value)
{
    ImGui::InputText(label, value.data(), value.capacity() + 1,
        ImGuiInputTextFlags_CallbackResize, ResizeStringInputCallback, &value);
}
} // namespace

void EditorNewProjectPanel::Draw(EditorContext& context, std::string& projectName,
    std::string& projectDirectory, ProjectTemplateId& selectedTemplate,
    bool sceneDirty, bool scriptDirty,
    const std::function<void(const ProjectTemplateResult&)>& onProjectCreated)
{
    if (!ImGui::BeginPopupModal("Create New Project", nullptr,
        ImGuiWindowFlags_AlwaysAutoResize))
        return;

    ImGui::TextWrapped("Create a new EMBER project from a built-in 2D template.");
    ImGui::Spacing();
    ImGui::Text("Project name");
    ImGui::SetNextItemWidth(420.0F);
    InputTextWithString("##NewProjectName", projectName);
    ImGui::Text("Project directory");
    ImGui::SetNextItemWidth(520.0F);
    InputTextWithString("##NewProjectDirectory", projectDirectory);
    const char* templateNames[] = {"Blank 2D", "2D Starter"};
    ImGui::SetNextItemWidth(240.0F);
    int selectedTemplateIndex = selectedTemplate == ProjectTemplateId::Starter2D ? 1 : 0;
    if (ImGui::Combo("Template", &selectedTemplateIndex, templateNames,
            static_cast<int>(std::size(templateNames))))
        selectedTemplate = selectedTemplateIndex == 1
            ? ProjectTemplateId::Starter2D : ProjectTemplateId::Blank2D;
    if (selectedTemplate == ProjectTemplateId::Blank2D)
        ImGui::TextDisabled("An empty scene and assets folder.");
    else
        ImGui::TextDisabled("A visible Player entity with WASD movement enabled.");

    ImGui::Separator();
    const bool canCreate = !projectName.empty() &&
        !projectDirectory.empty() && !context.isPlaying &&
        !sceneDirty && !scriptDirty;
    ImGui::BeginDisabled(!canCreate);
    if (ImGui::Button("Create Project", ImVec2(150.0F, 0.0F)))
    {
        ProjectTemplateResult result;
        std::string error;
        const auto templateId = selectedTemplate;
        if (!ProjectTemplateService::CreateProject(
                std::filesystem::u8path(projectDirectory), projectName,
                templateId, &result, &error))
        {
            std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                "Project creation failed: %.180s", error.c_str());
            context.logger.Error("Project", error);
        }
        else
        {
            if (onProjectCreated) onProjectCreated(result);
            const auto path = result.projectDirectory.u8string();
            const std::string createdPath(path.begin(), path.end());
            std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                "Created project: %.190s", createdPath.c_str());
            context.logger.Info("Project", "Created project: " + createdPath);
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
