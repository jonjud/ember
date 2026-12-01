#include "Editor/EditorUnsavedScriptExitDialogPanel.hpp"

#include <imgui.h>

namespace ember
{
void EditorUnsavedScriptExitDialogPanel::Draw(bool& pendingExit,
    bool sceneDirty, bool scriptSourceDirty,
    const std::function<bool()>& saveAndExit,
    const std::function<void()>& discardAndExit,
    const std::function<void()>& cancel)
{
    if (!pendingExit) return;
    ImGui::OpenPopup("Unsaved Changes");
    if (ImGui::BeginPopupModal("Unsaved Changes", nullptr,
        ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextUnformatted("EMBER has unsaved changes.");
        if (sceneDirty) ImGui::BulletText("Current Scene");
        if (scriptSourceDirty) ImGui::BulletText("Script Source Editor");
        ImGui::TextUnformatted("Save your changes before exiting?");
        if (ImGui::Button("Save and Exit", ImVec2(130.0F, 0.0F)))
        {
            if (saveAndExit && saveAndExit())
            {
                pendingExit = false;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Discard and Exit", ImVec2(130.0F, 0.0F)))
        {
            if (discardAndExit) discardAndExit();
            pendingExit = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(110.0F, 0.0F)))
        {
            if (cancel) cancel();
            pendingExit = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}
} // namespace ember
