#include "Editor/EditorProjectSettingsPanel.hpp"

#include "Editor/ClangdDiscovery.hpp"
#include "Editor/CompilationDatabase.hpp"
#include "Engine/Core/FileSystem.hpp"
#include "Engine/Project/ProjectConfigurationStore.hpp"

#include <imgui.h>

#include <cstdio>
#include <cstdlib>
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
}
void EditorProjectSettingsPanel::Draw(EditorContext& context,
    const std::filesystem::path& projectFilePath, std::string& projectName,
    char (&assetDirectory)[260], char (&startupScenePath)[260],
    std::string& clangdPath, std::string& compilationDatabasePath,
    std::string& compilationDatabaseStatus,
    std::unique_ptr<ClangdSession>& clangdSession,
    std::string& clangdSessionStatus,
    const std::function<bool()>& saveProjectSettings)
{
    ImGui::SetNextWindowPos(ImVec2(0.0F, 620.0F), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(280.0F, 260.0F), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Project Settings"))
    {
        ImGui::BeginDisabled(context.isPlaying);
        ImGui::SetNextItemWidth(-1.0F);
        InputTextString("Project Name", projectName);
        ImGui::SetNextItemWidth(-1.0F);
        ImGui::InputText("Asset Directory", assetDirectory, sizeof(assetDirectory));
        ImGui::SetNextItemWidth(-1.0F);
        ImGui::InputText("Startup Scene", startupScenePath, sizeof(startupScenePath));
        ImGui::TextDisabled("Scene path is relative to the .emberproject file.");
        ImGui::SeparatorText("Runtime");
        ImGui::Checkbox("Physics Interpolation",
            &context.projectConfiguration.physicsInterpolationEnabled);
        ImGui::TextDisabled("Smooths dynamic body rendering between fixed physics steps; gameplay uses simulated transforms.");
        ImGui::SeparatorText("Code Intelligence");
        ImGui::SetNextItemWidth(-1.0F);
        InputTextString("clangd Path", clangdPath);
        ImGui::TextDisabled("Optional executable path or folder. Leave empty to use EMBER_CLANGD_PATH, then PATH.");
        ImGui::SetNextItemWidth(-1.0F);
        InputTextString("Compilation Database", compilationDatabasePath);
        ImGui::TextDisabled("Path to compile_commands.json, relative to the project file. Empty disables compiler-aware indexing.");
        ProjectConfiguration candidate = context.projectConfiguration;
        candidate.compilationDatabasePath = PathFromUtf8(compilationDatabasePath);
        const auto configuredDatabase = ProjectConfigurationStore::ResolveCompilationDatabase(
            projectFilePath, candidate);
        if (ImGui::Button("Validate Compilation Database"))
        {
            const auto databasePath = configuredDatabase;
            CompilationDatabase database;
            if (!databasePath)
                compilationDatabaseStatus = "Enter a safe project-relative database path.";
            else if (!database.Load(*databasePath))
                compilationDatabaseStatus = database.GetError();
            else
                compilationDatabaseStatus = "Loaded " +
                    std::to_string(database.GetCommands().size()) + " translation units.";
        }
        if (!compilationDatabaseStatus.empty())
            ImGui::TextWrapped("%s", compilationDatabaseStatus.c_str());
        const char* environmentClangd = std::getenv("EMBER_CLANGD_PATH");
        const auto detectedClangd = ClangdDiscovery::Find(
            environmentClangd != nullptr && environmentClangd[0] != '\0'
                ? environmentClangd : clangdPath,
            std::getenv("PATH") != nullptr ? std::getenv("PATH") : "");
        if (detectedClangd)
            ImGui::TextWrapped("Available: %s", detectedClangd->string().c_str());
        else
            ImGui::TextDisabled("clangd not found. Semantic code indexing will remain unavailable.");

        const bool sessionActive = clangdSession &&
            clangdSession->GetState() != ClangdSession::State::Stopped;
        ImGui::BeginDisabled(sessionActive || !detectedClangd || !configuredDatabase);
        if (ImGui::Button("Start clangd"))
        {
            auto session = std::make_unique<ClangdSession>();
            const auto projectRoot = projectFilePath.parent_path().empty()
                ? std::filesystem::current_path() : projectFilePath.parent_path();
            if (session->Start(*detectedClangd, projectRoot, *configuredDatabase))
            {
                clangdSession = std::move(session);
                clangdSessionStatus = "clangd starting; waiting for LSP initialize response.";
                context.logger.Info("Code Intelligence", "Started optional clangd session.");
            }
            else
            {
                clangdSessionStatus = "Could not start clangd: " + session->GetError();
                context.logger.Warning("Code Intelligence", clangdSessionStatus);
            }
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!sessionActive);
        if (ImGui::Button("Stop clangd"))
        {
            clangdSession->Stop();
            clangdSession.reset();
            clangdSessionStatus = "clangd stopped.";
        }
        ImGui::EndDisabled();
        if (!clangdSessionStatus.empty())
            ImGui::TextWrapped("%s", clangdSessionStatus.c_str());
        if (clangdSession &&
            clangdSession->GetIndexingState() == ClangdSession::IndexingState::Indexing)
        {
            ImGui::Text("Background index: %s",
                clangdSession->GetIndexingMessage().c_str());
            const float progress = static_cast<float>(
                clangdSession->GetIndexingPercentage()) / 100.0F;
            ImGui::ProgressBar(progress, ImVec2(-1.0F, 0.0F));
            if (ImGui::SmallButton("Cancel indexing"))
            {
                // clangd exposes cancellation for individual LSP requests, not
                // its project-wide background-index queue. Stop the optional
                // process to cancel that work without blocking the Editor.
                clangdSession->Stop();
                clangdSession.reset();
                clangdSessionStatus = "Indexing cancelled; clangd stopped.";
            }
        }
        else if (clangdSession &&
            clangdSession->GetIndexingState() == ClangdSession::IndexingState::Complete)
        {
            ImGui::Text("Background index complete: %s",
                clangdSession->GetIndexingMessage().c_str());
        }
        if (ImGui::Button("Save Project Settings"))
        {
            if (saveProjectSettings())
            {
                std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                    "Project settings saved");
            }
        }
        ImGui::EndDisabled();
    }
    ImGui::End();
}
} // namespace ember
